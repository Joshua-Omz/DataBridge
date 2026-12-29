#include "xml_parser.h"
#include <ctype.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <libxml/xmlerror.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  size_t attr_count;
  size_t repeated_count;
  size_t mixed_count;
  size_t ns_count;
} XmlMappingStats;

static bool is_whitespace_only(const char *s) {
  if (s == NULL) {
    return true;
  }
  while (*s != '\0') {
    if (!isspace((unsigned char)*s)) {
      return false;
    }
    s++;
  }
  return true;
}

static bool ir_object_has_key(const DataNode *obj, const char *key) {
  if (obj == NULL || key == NULL) {
    return false;
  }
  for (size_t i = 0; i < obj->child_count; i++) {
    if (obj->children[i]->key != NULL &&
        strcmp(obj->children[i]->key, key) == 0) {
      return true;
    }
  }
  return false;
}

static size_t count_child_elements(xmlNodePtr parent) {
  size_t count = 0;
  for (xmlNodePtr c = parent->children; c != NULL; c = c->next) {
    if (c->type == XML_ELEMENT_NODE) {
      count++;
    }
  }
  return count;
}

static size_t count_named_children(xmlNodePtr parent, const xmlChar *name) {
  size_t count = 0;
  for (xmlNodePtr c = parent->children; c != NULL; c = c->next) {
    if (c->type == XML_ELEMENT_NODE && xmlStrEqual(c->name, name)) {
      count++;
    }
  }
  return count;
}

/* Collects direct XML_TEXT_NODE and XML_CDATA_SECTION_NODE content. */
static char *collect_direct_text(xmlNodePtr elem, bool *has_non_ws) {
  size_t cap = 64;
  size_t len = 0;
  char *buf = malloc(cap);
  if (buf == NULL) {
    return NULL;
  }
  buf[0] = '\0';
  *has_non_ws = false;

  for (xmlNodePtr c = elem->children; c != NULL; c = c->next) {
    if ((c->type == XML_TEXT_NODE || c->type == XML_CDATA_SECTION_NODE) &&
        c->content != NULL) {
      const char *chunk = (const char *)c->content;
      if (!is_whitespace_only(chunk)) {
        *has_non_ws = true;
      } else if (c->type == XML_TEXT_NODE) {
        continue;
      }
      size_t clen = strlen(chunk);
      if (len + clen + 1 > cap) {
        while (len + clen + 1 > cap) {
          cap *= 2;
        }
        char *tmp = realloc(buf, cap);
        if (tmp == NULL) {
          free(buf);
          return NULL;
        }
        buf = tmp;
      }
      memcpy(buf + len, chunk, clen);
      len += clen;
      buf[len] = '\0';
    }
  }

  return buf;
}

static DataNode *xml_elem_to_ir(xmlNodePtr elem, const char *override_key,
                                 bool use_override, XmlMappingStats *stats) {
  if (elem == NULL) {
    return NULL;
  }

  if ((elem->ns != NULL && elem->ns->prefix != NULL) || elem->nsDef != NULL) {
    stats->ns_count++;
  }

  const char *node_key = use_override ? override_key : (const char *)elem->name;
  size_t child_elems = count_child_elements(elem);
  bool has_attrs = (elem->properties != NULL);
  bool has_text = false;
  char *text = collect_direct_text(elem, &has_text);
  if (text == NULL) {
    return NULL;
  }

  /* Simple leaf element (no attributes, no child elements) */
  if (child_elems == 0 && !has_attrs) {
    DataNode *leaf = NULL;
    if (has_text) {
      leaf = node_create(NODE_STRING, node_key);
      if (leaf != NULL && node_set_string(leaf, text) != 0) {
        node_free(leaf);
        leaf = NULL;
      }
    } else {
      leaf = node_create(NODE_NULL, node_key);
    }
    free(text);
    return leaf;
  }

  DataNode *obj = node_create(NODE_OBJECT, node_key);
  if (obj == NULL) {
    free(text);
    return NULL;
  }

  /* Map XML attributes as "@attrName" properties */
  for (xmlAttrPtr attr = elem->properties; attr != NULL; attr = attr->next) {
    xmlChar *val = xmlGetProp(elem, attr->name);
    const char *aname = (const char *)attr->name;
    size_t key_len = strlen(aname) + 2;
    char *attr_key = malloc(key_len);
    if (attr_key == NULL) {
      xmlFree(val);
      free(text);
      node_free(obj);
      return NULL;
    }
    snprintf(attr_key, key_len, "@%s", aname);

    DataNode *attr_node = node_create(NODE_STRING, attr_key);
    free(attr_key);
    if (attr_node == NULL) {
      xmlFree(val);
      free(text);
      node_free(obj);
      return NULL;
    }
    attr_node->is_attr = true;
    if (node_set_string(attr_node, val != NULL ? (const char *)val : "") != 0 ||
        node_add_child(obj, attr_node) != 0) {
      xmlFree(val);
      node_free(attr_node);
      free(text);
      node_free(obj);
      return NULL;
    }
    xmlFree(val);
    stats->attr_count++;
  }

  /* Preserve text alongside attributes or mixed content using "#text" */
  if (has_text) {
    if (child_elems > 0) {
      stats->mixed_count++;
    }
    DataNode *txt_node = node_create(NODE_STRING, "#text");
    if (txt_node == NULL || node_set_string(txt_node, text) != 0 ||
        node_add_child(obj, txt_node) != 0) {
      node_free(txt_node);
      free(text);
      node_free(obj);
      return NULL;
    }
  }
  free(text);

  /* Convert child elements, grouping repeated sibling tags into NODE_ARRAY */
  for (xmlNodePtr cur = elem->children; cur != NULL; cur = cur->next) {
    if (cur->type != XML_ELEMENT_NODE) {
      continue;
    }
    const char *cname = (const char *)cur->name;
    if (ir_object_has_key(obj, cname)) {
      continue;
    }

    size_t occurrences = count_named_children(elem, cur->name);
    if (occurrences == 1) {
      DataNode *child = xml_elem_to_ir(cur, cname, true, stats);
      if (child == NULL || node_add_child(obj, child) != 0) {
        node_free(child);
        node_free(obj);
        return NULL;
      }
    } else {
      stats->repeated_count++;
      DataNode *arr = node_create(NODE_ARRAY, cname);
      if (arr == NULL) {
        node_free(obj);
        return NULL;
      }
      for (xmlNodePtr dup = elem->children; dup != NULL; dup = dup->next) {
        if (dup->type == XML_ELEMENT_NODE &&
            xmlStrEqual(dup->name, cur->name)) {
          DataNode *item = xml_elem_to_ir(dup, NULL, true, stats);
          if (item == NULL || node_add_child(arr, item) != 0) {
            node_free(item);
            node_free(arr);
            node_free(obj);
            return NULL;
          }
        }
      }
      if (node_add_child(obj, arr) != 0) {
        node_free(arr);
        node_free(obj);
        return NULL;
      }
    }
  }

  return obj;
}

static void print_trimmed_xml_error(const xmlError *err) {
  if (err == NULL || err->message == NULL) {
    fprintf(stderr, "[ERROR] XML parse error\n");
    return;
  }
  char msg[256];
  snprintf(msg, sizeof(msg), "%s", err->message);
  size_t len = strlen(msg);
  while (len > 0 && (msg[len - 1] == '\n' || msg[len - 1] == '\r')) {
    msg[--len] = '\0';
  }
  fprintf(stderr, "[ERROR] XML parse error at line %d, col %d: %s\n", err->line,
          err->int2, msg);
}

DataNode *parse_xml_to_ir(const char *xml_text) {
  if (xml_text == NULL || xml_text[0] == '\0') {
    fprintf(stderr, "[ERROR] XML input is empty or NULL\n");
    return NULL;
  }

  xmlResetLastError();
  xmlDocPtr doc = xmlReadMemory(
      xml_text, (int)strlen(xml_text), "input.xml", NULL,
      XML_PARSE_NONET | XML_PARSE_NOERROR | XML_PARSE_NOWARNING);
  if (doc == NULL) {
    print_trimmed_xml_error(xmlGetLastError());
    return NULL;
  }

  xmlNodePtr root = xmlDocGetRootElement(doc);
  if (root == NULL) {
    fprintf(stderr, "[ERROR] XML document has no root element\n");
    xmlFreeDoc(doc);
    return NULL;
  }

  XmlMappingStats stats = {0, 0, 0, 0};
  DataNode *ir_root = xml_elem_to_ir(root, NULL, false, &stats);
  xmlFreeDoc(doc);

  if (ir_root == NULL) {
    fprintf(stderr, "[ERROR] Failed to build IR from XML\n");
    return NULL;
  }

  if (stats.attr_count > 0) {
    fprintf(stderr,
            "[WARN] IR mapping: %zu XML attribute(s) mapped as '@name' "
            "properties\n",
            stats.attr_count);
  }
  if (stats.repeated_count > 0) {
    fprintf(stderr,
            "[WARN] IR mapping: %zu repeated XML element group(s) mapped to "
            "arrays\n",
            stats.repeated_count);
  }
  if (stats.mixed_count > 0) {
    fprintf(stderr,
            "[WARN] IR mapping: %zu mixed-content element(s) mapped using "
            "'#text'\n",
            stats.mixed_count);
  }
  if (stats.ns_count > 0) {
    fprintf(stderr,
            "[WARN] IR mapping: %zu XML namespace declaration/prefix(es) "
            "simplified to local names\n",
            stats.ns_count);
  }

  return ir_root;
}

static void print_xml_elements(xmlNodePtr node) {
  for (xmlNodePtr cur = node->children; cur != NULL; cur = cur->next) {
    if (cur->type == XML_ELEMENT_NODE) {
      printf("\n element name:%s\n", (const char *)cur->name);
      for (xmlAttrPtr attr = cur->properties; attr != NULL; attr = attr->next) {
        xmlChar *text = xmlGetProp(cur, attr->name);
        printf("%s:%s\n", (const char *)attr->name,
               text != NULL ? (const char *)text : "");
        xmlFree(text);
      }

      if (xmlChildElementCount(cur) == 0) {
        xmlChar *content = xmlNodeGetContent(cur);
        if (content != NULL && content[0] != '\0') {
          printf("value: %s\n", (const char *)content);
        }
        xmlFree(content);
      }

      print_xml_elements(cur);
    }
  }
}

int inspect_xml(const char *xml_text) {
  if (xml_text == NULL) {
    return 1;
  }

  xmlDocPtr doc = xmlReadMemory(xml_text, (int)strlen(xml_text), "input.xml",
                                NULL, XML_PARSE_NONET);
  if (doc == NULL) {
    fprintf(stderr, "[ERROR] Failed to parse XML\n");
    return 1;
  }

  xmlNodePtr root = xmlDocGetRootElement(doc);
  if (root == NULL) {
    fprintf(stderr, "[ERROR] Empty XML document\n");
    xmlFreeDoc(doc);
    return 1;
  }

  printf("Root name:\n %s\n", (const char *)root->name);
  print_xml_elements(root);
  xmlFreeDoc(doc);
  return 0;
}
