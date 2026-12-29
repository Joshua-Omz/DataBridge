#include "converter.h"
#include "exchange.h"
#include "filehandler.h"
#include "json_parser.h"
#include "validator.h"
#include "xml_parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_EXCHANGE_URL "https://httpbin.org/post"

static void print_usage(const char *prog) {
  fprintf(stderr,
          "Usage: %s --in <path> [--to <json|xml>] [--validate] "
          "[--exchange [url]] (default: %s)\n",
          prog, DEFAULT_EXCHANGE_URL);
}

static DataFormat parse_target_format(const char *str) {
  if (str == NULL) {
    return FORMAT_UNKNOWN;
  }
  if (strcmp(str, "json") == 0 || strcmp(str, "JSON") == 0) {
    return FORMAT_JSON;
  }
  if (strcmp(str, "xml") == 0 || strcmp(str, "XML") == 0) {
    return FORMAT_XML;
  }
  return FORMAT_UNKNOWN;
}

int main(int argc, char *argv[]) {
  const char *in_path = NULL;
  const char *to_str = NULL;
  const char *exchange_url = NULL;
  int validate_only = 0;

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--in") == 0) {
      if (i + 1 >= argc) {
        fprintf(stderr, "[ERROR] Missing path after --in\n");
        print_usage(argv[0]);
        return 1;
      }
      in_path = argv[++i];
    } else if (strcmp(argv[i], "--to") == 0) {
      if (i + 1 >= argc) {
        fprintf(stderr, "[ERROR] Missing format after --to\n");
        print_usage(argv[0]);
        return 1;
      }
      to_str = argv[++i];
    } else if (strcmp(argv[i], "--validate") == 0) {
      validate_only = 1;
    } else if (strcmp(argv[i], "--exchange") == 0) {
      if (i + 1 < argc && argv[i + 1][0] != '-') {
        exchange_url = argv[++i];
      } else {
        exchange_url = DEFAULT_EXCHANGE_URL;
      }
    } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
      print_usage(argv[0]);
      return 0;
    } else {
      fprintf(stderr, "[ERROR] Unknown argument '%s'\n", argv[i]);
      print_usage(argv[0]);
      return 1;
    }
  }

  if (in_path == NULL) {
    fprintf(stderr, "[ERROR] --in <path> is required\n");
    print_usage(argv[0]);
    return 1;
  }

  char *input = read_file(in_path);
  if (input == NULL) {
    return 1;
  }

  DataFormat in_fmt = detect_format(input);
  if (in_fmt == FORMAT_UNKNOWN) {
    fprintf(stderr,
            "[ERROR] Unknown input format in '%s' (expected JSON or XML)\n",
            in_path);
    free(input);
    return 2;
  }

  if (validate_only) {
    int vrc = validate_data(input, in_fmt);
    free(input);
    return (vrc == 0) ? 0 : 2;
  }

  DataFormat out_fmt = FORMAT_UNKNOWN;
  if (to_str != NULL) {
    out_fmt = parse_target_format(to_str);
    if (out_fmt == FORMAT_UNKNOWN) {
      fprintf(stderr,
              "[ERROR] Invalid target format '%s' (expected 'json' or 'xml')\n",
              to_str);
      free(input);
      return 2;
    }
  } else {
    out_fmt = (in_fmt == FORMAT_JSON) ? FORMAT_XML : FORMAT_JSON;
  }

  DataNode *ir = NULL;
  if (in_fmt == FORMAT_JSON) {
    ir = parse_json_to_ir(input);
  } else {
    ir = parse_xml_to_ir(input);
  }
  free(input);

  if (ir == NULL) {
    return 2;
  }

  char *output = NULL;
  if (out_fmt == FORMAT_JSON) {
    output = ir_to_json(ir);
  } else {
    output = ir_to_xml(ir);
  }
  node_free(ir);

  if (output == NULL) {
    fprintf(stderr, "[ERROR] Conversion to %s failed\n",
            out_fmt == FORMAT_JSON ? "JSON" : "XML");
    return 3;
  }

  if (exchange_url != NULL) {
    if (exchange_init() != 0) {
      fprintf(stderr, "[ERROR] Failed to initialize HTTP client\n");
      free(output);
      return 3;
    }

    const char *content_type =
        (out_fmt == FORMAT_JSON) ? "application/json" : "application/xml";
    ExchangeResult res;
    int erc = exchange_post(exchange_url, output, content_type, &res);

    if (erc != 0) {
      fprintf(stderr,
              "[ERROR] HTTP exchange to %s failed (%ld ms): %s\n",
              exchange_url, res.elapsed_ms,
              res.error_msg[0] != '\0' ? res.error_msg : "request error");
      if (res.response_body != NULL && res.response_body[0] != '\0') {
        fprintf(stderr, "[EXCHANGE_BODY_START]\n%s\n[EXCHANGE_BODY_END]\n",
                res.response_body);
      }
      exchange_result_free(&res);
      exchange_cleanup();
      free(output);
      return 3;
    }

    fprintf(stderr, "HTTP %ld OK (%ld ms) from %s\n", res.http_status,
            res.elapsed_ms, exchange_url);
    if (res.response_body != NULL && res.response_body[0] != '\0') {
      fprintf(stderr, "[EXCHANGE_BODY_START]\n%s\n[EXCHANGE_BODY_END]\n",
              res.response_body);
    }
    exchange_result_free(&res);
    exchange_cleanup();
  }

  printf("%s", output);
  free(output);
  return 0;
}
