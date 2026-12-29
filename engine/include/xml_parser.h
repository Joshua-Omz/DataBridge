#ifndef XML_PARSER_H
#define XML_PARSER_H

#include "converter.h"

/*
 * Parses a null-terminated XML string into a DataNode IR tree.
 * Caller owns the returned DataNode tree and must call node_free().
 * Logs structured parse errors and IR mapping warnings to stderr.
 * Returns NULL on failure.
 */
DataNode *parse_xml_to_ir(const char *xml_text);

/*
 * Parses and prints XML element names, attributes, and leaf text values.
 * Returns 0 on success, or 1 on failure.
 */
int inspect_xml(const char *xml_text);

#endif
