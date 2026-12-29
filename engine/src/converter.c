#include "converter.h"
#include <ctype.h>
#include <jansson.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup_cstr(const char *src) {
  if (src == NULL) {
    return NULL;
  }
  size_t len = strlen(src);
  char *copy = malloc(len + 1);
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, src, len + 1);
  return copy;
}

DataNode *node_create(NodeType type, const char *key) {
  DataNode *node = calloc(1, sizeof(DataNode));
  if (node == NULL) {
    return NULL;
  }

  node->type = type;
  if (key != NULL) {
    node->key = dup_cstr(key);
    if (node->key == NULL) {
      free(node);
      return NULL;
    }
  }

  return node;
}

int node_set_string(DataNode *node, const char *val) {
  if (node == NULL || val == NULL) {
    return 1;
  }
  char *copy = dup_cstr(val);
  if (copy == NULL) {
    return 1;
  }
  free(node->str_val);
  node->str_val = copy;
  node->type = NODE_STRING;
  return 0;
}

void node_set_int(DataNode *node, long long val) {
  if (node == NULL) {
    return;
  }
  node->type = NODE_NUMBER;
  node->is_int = true;
  node->int_val = val;
  node->num_val = (double)val;
}

void node_set_number(DataNode *node, double val) {
  if (node == NULL) {
    return;
  }
  node->type = NODE_NUMBER;
  node->is_int = false;
  node->num_val = val;
}

void node_set_bool(DataNode *node, bool val) {
  if (node == NULL) {
    return;
  }
  node->type = NODE_BOOL;
  node->bool_val = val;
}

int node_add_child(DataNode *parent, DataNode *child) {
  if (parent == NULL || child == NULL) {
    return 1;
  }

  DataNode **temp =
      realloc(parent->children, (parent->child_count + 1) * sizeof(DataNode *));
  if (temp == NULL) {
    return 1;
  }

  parent->children = temp;
  parent->children[parent->child_count] = child;
  parent->child_count++;
  return 0;
}

void node_free(DataNode *node) {
  if (node == NULL) {
    return;
  }

  for (size_t i = 0; i < node->child_count; i++) {
    node_free(node->children[i]);
  }
  free(node->children);
  free(node->str_val);
  free(node->key);
  free(node);
}

static json_t *ir_node_to_jansson(const DataNode *node) {
  if (node == NULL) {
    return json_null();
  }

  switch (node->type) {
  case NODE_NULL:
    return json_null();

  case NODE_BOOL:
    return json_boolean(node->bool_val);

  case NODE_NUMBER:
    if (node->is_int) {
      return json_integer((json_int_t)node->int_val);
    }
    if (!isfinite(node->num_val)) {
      fprintf(stderr, "[WARN] Non-finite number converted to null in JSON\n");
      return json_null();
    }
    return json_real(node->num_val);

  case NODE_STRING:
    return json_string(node->str_val != NULL ? node->str_val : "");

  case NODE_ARRAY: {
    json_t *arr = json_array();
    if (arr == NULL) {
      return NULL;
    }
    for (size_t i = 0; i < node->child_count; i++) {
      json_t *elem = ir_node_to_jansson(node->children[i]);
      if (elem == NULL || json_array_append_new(arr, elem) != 0) {
        json_decref(arr);
        return NULL;
      }
    }
    return arr;
  }

  case NODE_OBJECT: {
    json_t *obj = json_object();
    if (obj == NULL) {
      return NULL;
    }
    for (size_t i = 0; i < node->child_count; i++) {
      const DataNode *child = node->children[i];
      const char *k = (child->key != NULL) ? child->key : "value";
      json_t *val = ir_node_to_jansson(child);
      if (val == NULL || json_object_set_new(obj, k, val) != 0) {
        json_decref(obj);
        return NULL;
      }
    }
    return obj;
  }
  }

  return NULL;
}

char *ir_to_json(const DataNode *root) {
  if (root == NULL) {
    return NULL;
  }

  json_t *payload = ir_node_to_jansson(root);
  if (payload == NULL) {
    fprintf(stderr, "[ERROR] Failed to serialize IR to JSON object\n");
    return NULL;
  }

  json_t *top = payload;
  if (root->key != NULL && root->key[0] != '\0') {
    top = json_object();
    if (top == NULL || json_object_set_new(top, root->key, payload) != 0) {
      json_decref(payload);
      if (top != NULL && top != payload) {
        json_decref(top);
      }
      return NULL;
    }
  }

  char *dumped = json_dumps(top, JSON_INDENT(2) | JSON_PRESERVE_ORDER);
  json_decref(top);
  if (dumped == NULL) {
    fprintf(stderr, "[ERROR] json_dumps failed\n");
    return NULL;
  }

  size_t len = strlen(dumped);
  char *out = malloc(len + 2);
  if (out == NULL) {
    free(dumped);
    return NULL;
  }
  memcpy(out, dumped, len);
  out[len] = '\n';
  out[len + 1] = '\0';
  free(dumped);
  return out;
}

static void sanitize_xml_name(const char *raw, char *out, size_t out_cap,
                              bool *sanitized) {
  if (out_cap < 2) {
    if (out_cap == 1) {
      out[0] = '\0';
    }
    return;
  }

  if (raw == NULL || raw[0] == '\0') {
    snprintf(out, out_cap, "item");
    return;
  }

  size_t idx = 0;
  const char *p = raw;
  if (!isalpha((unsigned char)*p) && *p != '_') {
    out[idx++] = '_';
    if (sanitized != NULL) {
      *sanitized = true;
    }
    if (*p == '@') {
      p++;
    }
  }

  while (*p != '\0' && idx + 1 < out_cap) {
    unsigned char ch = (unsigned char)*p;
    if (isalnum(ch) || ch == '_' || ch == '-' || ch == '.') {
      out[idx++] = (char)ch;
    } else {
      out[idx++] = '_';
      if (sanitized != NULL) {
        *sanitized = true;
      }
    }
    p++;
  }
  out[idx] = '\0';
}

static void format_primitive(const DataNode *node, char *buf, size_t buf_cap) {
  if (node == NULL || buf_cap == 0) {
    return;
  }
  switch (node->type) {
  case NODE_STRING:
    snprintf(buf, buf_cap, "%s", node->str_val != NULL ? node->str_val : "");
    break;
  case NODE_NUMBER:
    if (node->is_int) {
      snprintf(buf, buf_cap, "%lld", node->int_val);
    } else {
      snprintf(buf, buf_cap, "%.15g", node->num_val);
    }
    break;
  case NODE_BOOL:
    snprintf(buf, buf_cap, "%s", node->bool_val ? "true" : "false");
    break;
  case NODE_NULL:
  case NODE_OBJECT:
  case NODE_ARRAY:
    buf[0] = '\0';
    break;
  }
}

static bool is_attr_node(const DataNode *node) {
  if (node == NULL) {
    return false;
  }
  if (node->is_attr) {
    return true;
  }
  return (node->key != NULL && node->key[0] == '@' && node->key[1] != '\0');
}

static int add_xml_text(xmlNodePtr elem, const char *str) {
  xmlNodePtr txt = xmlNewText(BAD_CAST(str != NULL ? str : ""));
  if (txt == NULL) {
    return 1;
  }
  if (xmlAddChild(elem, txt) == NULL) {
    xmlFreeNode(txt);
    return 1;
  }
  return 0;
}

static int append_ir_to_xml_node(xmlNodePtr xml_parent, const DataNode *node,
                                 const char *fallback_name,
                                 bool *warned_sanitize) {
  if (xml_parent == NULL || node == NULL) {
    return 1;
  }

  /* Attribute child inside an object -> XML attribute on parent tag */
  if (is_attr_node(node)) {
    if (node->type == NODE_OBJECT || node->type == NODE_ARRAY) {
      fprintf(stderr,
              "[WARN] Complex value on attribute key '%s' mapped to element\n",
              node->key);
    } else {
      const char *raw_attr =
          (node->key[0] == '@') ? (node->key + 1) : node->key;
      char attr_name[128];
      sanitize_xml_name(raw_attr, attr_name, sizeof(attr_name),
                        warned_sanitize);

      if (node->type == NODE_STRING) {
        xmlSetProp(xml_parent, BAD_CAST attr_name,
                   BAD_CAST(node->str_val != NULL ? node->str_val : ""));
      } else {
        char val_buf[128];
        format_primitive(node, val_buf, sizeof(val_buf));
        xmlSetProp(xml_parent, BAD_CAST attr_name, BAD_CAST val_buf);
      }
      return 0;
    }
  }

  /* Mixed-content / text-node convention "#text" -> text inside parent tag */
  if (node->key != NULL && strcmp(node->key, "#text") == 0 &&
      node->type != NODE_OBJECT && node->type != NODE_ARRAY) {
    if (node->type == NODE_STRING) {
      return add_xml_text(xml_parent, node->str_val);
    }
    char val_buf[128];
    format_primitive(node, val_buf, sizeof(val_buf));
    return add_xml_text(xml_parent, val_buf);
  }

  char tag_name[128];
  const char *raw_name = (node->key != NULL) ? node->key : fallback_name;
  sanitize_xml_name(raw_name, tag_name, sizeof(tag_name), warned_sanitize);

  /* Arrays emit repeated <tag_name> sibling elements inside xml_parent */
  if (node->type == NODE_ARRAY) {
    if (node->child_count == 0) {
      xmlNodePtr empty_elem =
          xmlNewChild(xml_parent, NULL, BAD_CAST tag_name, NULL);
      return (empty_elem == NULL) ? 1 : 0;
    }

    for (size_t i = 0; i < node->child_count; i++) {
      const DataNode *child = node->children[i];
      if (child->type == NODE_ARRAY) {
        xmlNodePtr wrapper =
            xmlNewChild(xml_parent, NULL, BAD_CAST tag_name, NULL);
        if (wrapper == NULL) {
          return 1;
        }
        if (append_ir_to_xml_node(wrapper, child, "item", warned_sanitize) !=
            0) {
          return 1;
        }
      } else {
        if (append_ir_to_xml_node(xml_parent, child, tag_name,
                                  warned_sanitize) != 0) {
          return 1;
        }
      }
    }
    return 0;
  }

  xmlNodePtr elem = xmlNewChild(xml_parent, NULL, BAD_CAST tag_name, NULL);
  if (elem == NULL) {
    return 1;
  }

  if (node->type == NODE_OBJECT) {
    for (size_t i = 0; i < node->child_count; i++) {
      if (append_ir_to_xml_node(elem, node->children[i], "item",
                                warned_sanitize) != 0) {
        return 1;
      }
    }
  } else if (node->type == NODE_STRING) {
    return add_xml_text(elem, node->str_val);
  } else if (node->type == NODE_NUMBER || node->type == NODE_BOOL) {
    char val_buf[128];
    format_primitive(node, val_buf, sizeof(val_buf));
    return add_xml_text(elem, val_buf);
  }

  return 0;
}

char *ir_to_xml(const DataNode *root) {
  if (root == NULL) {
    return NULL;
  }

  const DataNode *target = root;
  const char *raw_root_name = "root";

  if (root->key != NULL && root->key[0] != '\0') {
    raw_root_name = root->key;
  } else if (root->type == NODE_OBJECT && root->child_count == 1 &&
             root->children[0]->type == NODE_OBJECT &&
             root->children[0]->key != NULL &&
             !is_attr_node(root->children[0])) {
    target = root->children[0];
    raw_root_name = target->key;
  }

  bool warned_sanitize = false;
  char root_name[128];
  sanitize_xml_name(raw_root_name, root_name, sizeof(root_name),
                    &warned_sanitize);

  xmlDocPtr doc = xmlNewDoc(BAD_CAST "1.0");
  if (doc == NULL) {
    return NULL;
  }

  xmlNodePtr xml_root = xmlNewNode(NULL, BAD_CAST root_name);
  if (xml_root == NULL) {
    xmlFreeDoc(doc);
    return NULL;
  }
  xmlDocSetRootElement(doc, xml_root);

  int status = 0;
  if (target->type == NODE_OBJECT) {
    for (size_t i = 0; i < target->child_count; i++) {
      if (append_ir_to_xml_node(xml_root, target->children[i], "item",
                                &warned_sanitize) != 0) {
        status = 1;
        break;
      }
    }
  } else if (target->type == NODE_ARRAY) {
    for (size_t i = 0; i < target->child_count; i++) {
      if (append_ir_to_xml_node(xml_root, target->children[i], "item",
                                &warned_sanitize) != 0) {
        status = 1;
        break;
      }
    }
  } else if (target->type == NODE_STRING) {
    xmlNodeAddContent(
        xml_root, BAD_CAST(target->str_val != NULL ? target->str_val : ""));
  } else if (target->type == NODE_NUMBER || target->type == NODE_BOOL) {
    char val_buf[128];
    format_primitive(target, val_buf, sizeof(val_buf));
    xmlNodeAddContent(xml_root, BAD_CAST val_buf);
  }

  if (status != 0) {
    xmlFreeDoc(doc);
    return NULL;
  }

  if (warned_sanitize) {
    fprintf(stderr,
            "[WARN] One or more JSON keys were sanitized for valid XML naming\n");
  }

  xmlChar *xml_mem = NULL;
  int xml_len = 0;
  xmlDocDumpFormatMemoryEnc(doc, &xml_mem, &xml_len, "UTF-8", 1);
  xmlFreeDoc(doc);

  if (xml_mem == NULL || xml_len < 0) {
    if (xml_mem != NULL) {
      xmlFree(xml_mem);
    }
    return NULL;
  }

  char *out = malloc((size_t)xml_len + 1);
  if (out == NULL) {
    xmlFree(xml_mem);
    return NULL;
  }
  memcpy(out, xml_mem, (size_t)xml_len);
  out[xml_len] = '\0';
  xmlFree(xml_mem);
  return out;
}
