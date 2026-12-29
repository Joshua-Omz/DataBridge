#include "validator.h"
#include <ctype.h>
#include <jansson.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <libxml/xmlerror.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

DataFormat detect_format(const char *data) {
  if (data == NULL) {
    return FORMAT_UNKNOWN;
  }

  while (*data != '\0' && isspace((unsigned char)*data)) {
    data++;
  }

  if (*data == '{' || *data == '[') {
    return FORMAT_JSON;
  }
  if (*data == '<') {
    return FORMAT_XML;
  }
  return FORMAT_UNKNOWN;
}

int validate_data(const char *data, DataFormat format) {
  if (data == NULL || data[0] == '\0') {
    fprintf(stderr, "[ERROR] Validation failed: empty input\n");
    return 1;
  }

  if (format == FORMAT_JSON) {
    json_error_t error;
    json_t *root = json_loads(data, JSON_REJECT_DUPLICATES, &error);
    if (root == NULL) {
      fprintf(stderr, "[ERROR] JSON validation failed at line %d, col %d: %s\n",
              error.line, error.column, error.text);
      return 1;
    }

    const char *kind = json_is_object(root) ? "object" : "array";
    size_t count =
        json_is_object(root) ? json_object_size(root) : json_array_size(root);
    fprintf(stderr, "[INFO] Valid JSON (%s with %zu top-level %s)\n", kind,
            count, count == 1 ? "item" : "items");
    json_decref(root);
    return 0;
  }

  if (format == FORMAT_XML) {
    xmlResetLastError();
    xmlDocPtr doc = xmlReadMemory(
        data, (int)strlen(data), "input.xml", NULL,
        XML_PARSE_NONET | XML_PARSE_NOERROR | XML_PARSE_NOWARNING);
    if (doc == NULL) {
      const xmlError *err = xmlGetLastError();
      if (err != NULL && err->message != NULL) {
        char msg[256];
        snprintf(msg, sizeof(msg), "%s", err->message);
        size_t len = strlen(msg);
        while (len > 0 && (msg[len - 1] == '\n' || msg[len - 1] == '\r')) {
          msg[--len] = '\0';
        }
        fprintf(stderr,
                "[ERROR] XML validation failed at line %d, col %d: %s\n",
                err->line, err->int2, msg);
      } else {
        fprintf(stderr, "[ERROR] XML validation failed: malformed syntax\n");
      }
      return 1;
    }

    xmlNodePtr root = xmlDocGetRootElement(doc);
    if (root == NULL) {
      fprintf(stderr, "[ERROR] XML validation failed: missing root element\n");
      xmlFreeDoc(doc);
      return 1;
    }

    unsigned long children = xmlChildElementCount(root);
    fprintf(stderr, "[INFO] Valid XML (root <%s>, %lu direct child %s)\n",
            (const char *)root->name, children,
            children == 1 ? "element" : "elements");
    xmlFreeDoc(doc);
    return 0;
  }

  fprintf(stderr, "[ERROR] Validation failed: unknown data format\n");
  return 1;
}
