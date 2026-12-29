#ifndef VALIDATOR_H
#define VALIDATOR_H

typedef enum { FORMAT_UNKNOWN = 0, FORMAT_JSON, FORMAT_XML } DataFormat;

/* Detects JSON vs XML by inspecting the first non-whitespace character. */
DataFormat detect_format(const char *data);

/*
 * Validates JSON or XML syntax and structure without emitting converted output.
 * Logs structured validation failures to stderr.
 * Returns 0 if valid, or non-zero on validation error.
 */
int validate_data(const char *data, DataFormat format);

#endif
