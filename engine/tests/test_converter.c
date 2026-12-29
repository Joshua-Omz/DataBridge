#include "converter.h"
#include "json_parser.h"
#include "validator.h"
#include "xml_parser.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_ir_lifecycle(void) {
  DataNode *root = node_create(NODE_OBJECT, NULL);
  assert(root != NULL);

  DataNode *name = node_create(NODE_STRING, "name");
  assert(name != NULL);
  assert(node_set_string(name, "DataBridge") == 0);
  assert(node_add_child(root, name) == 0);

  DataNode *ver = node_create(NODE_NUMBER, "version");
  assert(ver != NULL);
  node_set_int(ver, 2);
  assert(node_add_child(root, ver) == 0);

  assert(root->child_count == 2);

  char *json = ir_to_json(root);
  assert(json != NULL);
  assert(strstr(json, "\"name\": \"DataBridge\"") != NULL);
  assert(strstr(json, "\"version\": 2") != NULL);
  free(json);

  char *xml = ir_to_xml(root);
  assert(xml != NULL);
  assert(strstr(xml, "<root>") != NULL);
  assert(strstr(xml, "<name>DataBridge</name>") != NULL);
  assert(strstr(xml, "<version>2</version>") != NULL);
  free(xml);

  node_free(root);
}

static void test_json_to_xml_escaping_and_arrays(void) {
  const char *json =
      "{"
      "  \"123bad\": \"A & B < C\","
      "  \"tags\": [\"alpha\", \"beta\"]"
      "}";

  DataNode *ir = parse_json_to_ir(json);
  assert(ir != NULL);

  char *xml = ir_to_xml(ir);
  node_free(ir);
  assert(xml != NULL);
  assert(validate_data(xml, FORMAT_XML) == 0);
  assert(strstr(xml, "<_123bad>A &amp; B &lt; C</_123bad>") != NULL);
  assert(strstr(xml, "<tags>alpha</tags>") != NULL);
  assert(strstr(xml, "<tags>beta</tags>") != NULL);
  free(xml);
}

static void test_xml_to_json_and_roundtrip(void) {
  const char *xml =
      "<catalog>"
      "  <book id=\"b1\">"
      "    <title>C Programming</title>"
      "    <authors>"
      "      <author>K</author>"
      "      <author>R</author>"
      "    </authors>"
      "  </book>"
      "</catalog>";

  DataNode *ir1 = parse_xml_to_ir(xml);
  assert(ir1 != NULL);

  char *json = ir_to_json(ir1);
  node_free(ir1);
  assert(json != NULL);
  assert(validate_data(json, FORMAT_JSON) == 0);
  assert(strstr(json, "\"catalog\"") != NULL);
  assert(strstr(json, "\"@id\": \"b1\"") != NULL);

  DataNode *ir2 = parse_json_to_ir(json);
  free(json);
  assert(ir2 != NULL);

  char *xml2 = ir_to_xml(ir2);
  node_free(ir2);
  assert(xml2 != NULL);
  assert(validate_data(xml2, FORMAT_XML) == 0);
  assert(strstr(xml2, "<catalog>") != NULL);
  assert(strstr(xml2, "<book id=\"b1\">") != NULL);
  assert(strstr(xml2, "<author>K</author>") != NULL);
  assert(strstr(xml2, "<author>R</author>") != NULL);
  free(xml2);
}

int main(void) {
  test_ir_lifecycle();
  test_json_to_xml_escaping_and_arrays();
  test_xml_to_json_and_roundtrip();
  printf("test_converter: all assertions passed\n");
  return 0;
}
