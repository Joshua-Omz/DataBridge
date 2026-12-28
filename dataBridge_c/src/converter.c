#include "converter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

DataNode *node_create(NodeType type, const char *key) {
  DataNode *node = calloc(1, sizeof(DataNode));
  if (node == NULL) {
    return NULL;
  }

  node->type = type;
  if (key != NULL) {
    node->key = malloc(strlen(key) + 1);
    if (node->key == NULL) {
      free(node);
      return NULL;
    }
    node->key = strcpy(node->key, key);
  }

  return node;
}
