#ifndef CONVERTER_H
#define CONVERTER_H

#include <stdbool.h>
#include <stddef.h>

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
  long long int_val;
  bool is_int;
  bool bool_val;
  bool is_attr;
  struct DataNode **children;
  size_t child_count;
} DataNode;

/* Lifecycle and IR builder functions. Caller owns returned DataNode trees. */
DataNode *node_create(NodeType type, const char *key);
int node_set_string(DataNode *node, const char *val);
void node_set_int(DataNode *node, long long val);
void node_set_number(DataNode *node, double val);
void node_set_bool(DataNode *node, bool val);
int node_add_child(DataNode *parent, DataNode *child);
void node_free(DataNode *node);

/*
 * Serializes an IR tree to formatted JSON or XML text.
 * Caller owns the returned heap buffer and must call free().
 * Returns NULL on failure.
 */
char *ir_to_json(const DataNode *root);
char *ir_to_xml(const DataNode *root);

#endif
