#include "converter.h"
#include "json_parser.h"
#include "validator.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_detect_json_format(void) {
  assert(detect_format("{\"a\": 1}") == FORMAT_JSON);
  assert(detect_format("   \n\t [1, 2, 3]") == FORMAT_JSON);
  assert(detect_format("not json") == FORMAT_UNKNOWN);
  assert(detect_format(NULL) == FORMAT_UNKNOWN);
}

static void test_validate_json_cases(void) {
  assert(validate_data("{\"name\": \"Ada\", \"id\": 42}", FORMAT_JSON) == 0);
  assert(validate_data("[1, true, null, \"ok\"]", FORMAT_JSON) == 0);
  assert(validate_data("{\"broken\": [1, 2", FORMAT_JSON) != 0);
  assert(validate_data("{\"dup\": 1, \"dup\": 2}", FORMAT_JSON) != 0);
  assert(validate_data("", FORMAT_JSON) != 0);
}

static void test_parse_json_to_ir_types(void) {
  const char *src =
      "{"
      "  \"title\": \"DataBridge\","
      "  \"count\": 7,"
      "  \"rating\": 4.75,"
      "  \"active\": true,"
      "  \"empty\": null,"
      "  \"tags\": [\"c11\", \"json\"]"
      "}";

  DataNode *root = parse_json_to_ir(src);
  assert(root != NULL);
  assert(root->type == NODE_OBJECT);
  assert(root->key == NULL);
  assert(root->child_count == 6);

  assert(strcmp(root->children[0]->key, "title") == 0);
  assert(root->children[0]->type == NODE_STRING);
  assert(strcmp(root->children[0]->str_val, "DataBridge") == 0);

  assert(strcmp(root->children[1]->key, "count") == 0);
  assert(root->children[1]->type == NODE_NUMBER);
  assert(root->children[1]->is_int == true);
  assert(root->children[1]->int_val == 7);

  assert(strcmp(root->children[2]->key, "rating") == 0);
  assert(root->children[2]->type == NODE_NUMBER);
  assert(root->children[2]->is_int == false);
  assert(fabs(root->children[2]->num_val - 4.75) < 1e-9);

  assert(strcmp(root->children[3]->key, "active") == 0);
  assert(root->children[3]->type == NODE_BOOL);
  assert(root->children[3]->bool_val == true);

  assert(strcmp(root->children[4]->key, "empty") == 0);
  assert(root->children[4]->type == NODE_NULL);

  assert(strcmp(root->children[5]->key, "tags") == 0);
  assert(root->children[5]->type == NODE_ARRAY);
  assert(root->children[5]->child_count == 2);
  assert(strcmp(root->children[5]->children[0]->str_val, "c11") == 0);
  assert(strcmp(root->children[5]->children[1]->str_val, "json") == 0);

  node_free(root);
}

static void test_parse_invalid_json_returns_null(void) {
  assert(parse_json_to_ir(NULL) == NULL);
  assert(parse_json_to_ir("{invalid}") == NULL);
}

int main(void) {
  test_detect_json_format();
  test_validate_json_cases();
  test_parse_json_to_ir_types();
  test_parse_invalid_json_returns_null();
  printf("test_json: all assertions passed\n");
  return 0;
}
