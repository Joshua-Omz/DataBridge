#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include "converter.h"

/*
 * Parses a null-terminated JSON string into a DataNode IR tree.
 * Caller owns the returned DataNode tree and must call node_free().
 * Logs structured error details to stderr and returns NULL on parse failure.
 */
DataNode *parse_json_to_ir(const char *json_text);

/*
 * Parses and prints the structure/values of a null-terminated JSON string.
 * Expects the JSON root to be an object.
 * Returns 0 on success, or 1 if input is NULL, invalid JSON, or not an object.
 */
int inspect_json(const char *json_text);

#endif
