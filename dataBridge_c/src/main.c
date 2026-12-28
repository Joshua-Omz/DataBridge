#include "filehandler.h"
#include "json_parser.h"
#include "validator.h"
#include "xml_parser.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char *argv[]) {

  // check if at least one argument is passed

  printf("==WELCOME TO DATA_BRIDGE== \n");
  printf("--------------------------\n");
  if (argc < 2) {
    printf("Usage: %s <filename>\n", argv[0]);
    return 1;
  }

  char *data = read_file(argv[1]);
  if (data == NULL) {
    printf("Error reading file\n");
    return 1;
  }

  switch (detect_format(data)) {
  case FORMAT_JSON:
    // case for json
    printf("JSON format detected\n");
    if (inspect_json(data) != 0) {
      printf("Error inspecting JSON\n");
      free(data);
      return 1;
    }

    break;
    // case for XML
  case FORMAT_XML:
    printf("XML format detected\n");
    if (inspect_xml(data) != 0) {
      printf("huwa huwa error inspecting XML\n");
    }

    break;

  case FORMAT_UNKNOWN:
    printf("Unknown format\n");
    break;
  }
  free(data);

  return 0;
}
