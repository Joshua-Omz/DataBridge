#ifndef CONVERTER_H
#define CONVERTER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
  NODE_OBJECT,
  NODE_ARRAY,
  NODE_STRING,
  NODE_NUMBER,
  NODE_BOOL,
  NODE_NULL
} NodeType;

typedef struct DataNode {
  NodeType type;
  char *key;
  char *str_val;
  double num_val;
  bool bool_val;
  struct DataNode **children;
  size_t child_count;
} DataNode;

DataNode *node_create(NodeType type, const char *key);
int node_add_child(DataNode *parent, DataNode *child);
void node_free(DataNode *node);

#endif
