#include "json_parser.h"
#include <jansson.h>
#include <stdio.h>

static DataNode *jansson_to_ir(const json_t *jnode, const char *key) {
  if (jnode == NULL) {
    return NULL;
  }

  if (json_is_object(jnode)) {
    DataNode *obj = node_create(NODE_OBJECT, key);
    if (obj == NULL) {
      return NULL;
    }
    const char *k;
    json_t *v;
    json_object_foreach((json_t *)jnode, k, v) {
      DataNode *child = jansson_to_ir(v, k);
      if (child == NULL || node_add_child(obj, child) != 0) {
        node_free(child);
        node_free(obj);
        return NULL;
      }
    }
    return obj;
  }

  if (json_is_array(jnode)) {
    DataNode *arr = node_create(NODE_ARRAY, key);
    if (arr == NULL) {
      return NULL;
    }
    size_t count = json_array_size(jnode);
    for (size_t i = 0; i < count; i++) {
      json_t *elem = json_array_get(jnode, i);
      DataNode *child = jansson_to_ir(elem, NULL);
      if (child == NULL || node_add_child(arr, child) != 0) {
        node_free(child);
        node_free(arr);
        return NULL;
      }
    }
    return arr;
  }

  if (json_is_string(jnode)) {
    DataNode *str = node_create(NODE_STRING, key);
    if (str == NULL || node_set_string(str, json_string_value(jnode)) != 0) {
      node_free(str);
      return NULL;
    }
    return str;
  }

  if (json_is_integer(jnode)) {
    DataNode *num = node_create(NODE_NUMBER, key);
    if (num == NULL) {
      return NULL;
    }
    node_set_int(num, (long long)json_integer_value(jnode));
    return num;
  }

  if (json_is_real(jnode)) {
    DataNode *num = node_create(NODE_NUMBER, key);
    if (num == NULL) {
      return NULL;
    }
    node_set_number(num, json_real_value(jnode));
    return num;
  }

  if (json_is_boolean(jnode)) {
    DataNode *b = node_create(NODE_BOOL, key);
    if (b == NULL) {
      return NULL;
    }
    node_set_bool(b, json_is_true(jnode));
    return b;
  }

  return node_create(NODE_NULL, key);
}

DataNode *parse_json_to_ir(const char *json_text) {
  if (json_text == NULL) {
    fprintf(stderr, "[ERROR] JSON input is NULL\n");
    return NULL;
  }

  json_error_t error;
  json_t *root = json_loads(json_text, 0, &error);
  if (root == NULL) {
    fprintf(stderr, "[ERROR] JSON parse error at line %d, col %d: %s\n",
            error.line, error.column, error.text);
    return NULL;
  }

  DataNode *ir_root = jansson_to_ir(root, NULL);
  json_decref(root);

  if (ir_root == NULL) {
    fprintf(stderr, "[ERROR] Failed to build IR from JSON\n");
  }
  return ir_root;
}

/* Recursively prints any Jansson node (object, array, or primitive value). */
static void inspect_node(const json_t *node) {
  if (json_is_object(node)) {
    printf("{\n");
    const char *key;
    json_t *value;
    json_object_foreach((json_t *)node, key, value) {
      printf("  %s: ", key);
      inspect_node(value);
    }
    printf("}\n");
  } else if (json_is_array(node)) {
    printf("[\n");
    for (size_t i = 0; i < json_array_size(node); i++) {
      json_t *element = json_array_get(node, i);
      inspect_node(element);
    }
    printf("]\n");
  } else if (json_is_string(node)) {
    printf("%s\n", json_string_value(node));
  } else if (json_is_integer(node)) {
    printf("%lld\n", (long long)json_integer_value(node));
  } else if (json_is_real(node)) {
    printf("%g\n", json_real_value(node));
  } else if (json_is_boolean(node)) {
    printf("%s\n", json_is_true(node) ? "true" : "false");
  } else if (json_is_null(node)) {
    printf("null\n");
  }
}

int inspect_json(const char *json_text) {
  if (json_text == NULL) {
    return 1;
  }

  json_error_t error;
  json_t *root = json_loads(json_text, 0, &error);
  if (root == NULL) {
    fprintf(stderr, "[ERROR] Error on line %d: %s\n", error.line, error.text);
    return 1;
  }

  if (!json_is_object(root)) {
    fprintf(stderr, "[ERROR] Root is not a JSON object\n");
    json_decref(root);
    return 1;
  }

  size_t size = json_object_size(root);
  printf("Object contains %zu elements:\n", size);

  inspect_node(root);
  json_decref(root);
  return 0;
}
