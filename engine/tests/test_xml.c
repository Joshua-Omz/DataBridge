#include "converter.h"
#include "validator.h"
#include "xml_parser.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const DataNode *find_child(const DataNode *parent, const char *key) {
  for (size_t i = 0; i < parent->child_count; i++) {
    if (parent->children[i]->key != NULL &&
        strcmp(parent->children[i]->key, key) == 0) {
      return parent->children[i];
    }
  }
  return NULL;
}

static void test_detect_xml_format(void) {
  assert(detect_format("<root><x>1</x></root>") == FORMAT_XML);
  assert(detect_format("  \n<?xml version=\"1.0\"?><a/>") == FORMAT_XML);
  assert(detect_format("") == FORMAT_UNKNOWN);
}

static void test_validate_xml_cases(void) {
  assert(validate_data("<order id=\"1\"><item>Pen</item></order>",
                       FORMAT_XML) == 0);
  assert(validate_data("<order><item>Pen</order>", FORMAT_XML) != 0);
  assert(validate_data("", FORMAT_XML) != 0);
}

static void test_parse_xml_attributes_repeated_cdata_and_mixed(void) {
  const char *xml =
      "<order id=\"ord_1\" priority=\"high\">"
      "  <empty />"
      "  <note>Hello <b>world</b>!</note>"
      "  <desc><![CDATA[A & B <tag>]]></desc>"
      "  <roles>"
      "    <role>admin</role>"
      "    <role>editor</role>"
      "  </roles>"
      "</order>";

  DataNode *root = parse_xml_to_ir(xml);
  assert(root != NULL);
  assert(root->type == NODE_OBJECT);
  assert(strcmp(root->key, "order") == 0);

  const DataNode *id_attr = find_child(root, "@id");
  assert(id_attr != NULL);
  assert(id_attr->is_attr == true);
  assert(strcmp(id_attr->str_val, "ord_1") == 0);

  const DataNode *empty_node = find_child(root, "empty");
  assert(empty_node != NULL);
  assert(empty_node->type == NODE_NULL);

  const DataNode *note = find_child(root, "note");
  assert(note != NULL && note->type == NODE_OBJECT);
  const DataNode *note_txt = find_child(note, "#text");
  assert(note_txt != NULL && strcmp(note_txt->str_val, "Hello !") == 0);
  const DataNode *bold = find_child(note, "b");
  assert(bold != NULL && strcmp(bold->str_val, "world") == 0);

  const DataNode *desc = find_child(root, "desc");
  assert(desc != NULL && desc->type == NODE_STRING);
  assert(strcmp(desc->str_val, "A & B <tag>") == 0);

  const DataNode *roles = find_child(root, "roles");
  assert(roles != NULL && roles->type == NODE_OBJECT);
  const DataNode *role_arr = find_child(roles, "role");
  assert(role_arr != NULL && role_arr->type == NODE_ARRAY);
  assert(role_arr->child_count == 2);
  assert(strcmp(role_arr->children[0]->str_val, "admin") == 0);
  assert(strcmp(role_arr->children[1]->str_val, "editor") == 0);

  node_free(root);
}

static void test_parse_invalid_xml_returns_null(void) {
  assert(parse_xml_to_ir(NULL) == NULL);
  assert(parse_xml_to_ir("<unclosed>") == NULL);
}

int main(void) {
  test_detect_xml_format();
  test_validate_xml_cases();
  test_parse_xml_attributes_repeated_cdata_and_mixed();
  test_parse_invalid_xml_returns_null();
  printf("test_xml: all assertions passed\n");
  return 0;
}
