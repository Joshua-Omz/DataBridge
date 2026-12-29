#include "filehandler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *read_file(const char *file_name) {
  if (file_name == NULL) {
    fprintf(stderr, "[ERROR] read_file: file_name is NULL\n");
    return NULL;
  }

  FILE *file = fopen(file_name, "rb");
  if (file == NULL) {
    fprintf(stderr, "[ERROR] Failed to open file '%s'\n", file_name);
    return NULL;
  }

  if (fseek(file, 0, SEEK_END) != 0) {
    fprintf(stderr, "[ERROR] Failed to seek end of '%s'\n", file_name);
    fclose(file);
    return NULL;
  }

  long file_size = ftell(file);
  if (file_size < 0) {
    fprintf(stderr, "[ERROR] Failed to determine size of '%s'\n", file_name);
    fclose(file);
    return NULL;
  }

  if (fseek(file, 0, SEEK_SET) != 0) {
    fprintf(stderr, "[ERROR] Failed to rewind '%s'\n", file_name);
    fclose(file);
    return NULL;
  }

  char *buffer = malloc((size_t)file_size + 1);
  if (buffer == NULL) {
    fprintf(stderr, "[ERROR] Out of memory reading '%s'\n", file_name);
    fclose(file);
    return NULL;
  }

  size_t bytes_read = 0;
  if (file_size > 0) {
    bytes_read = fread(buffer, 1, (size_t)file_size, file);
    if (bytes_read < (size_t)file_size && ferror(file)) {
      fprintf(stderr, "[ERROR] I/O error while reading '%s'\n", file_name);
      fclose(file);
      free(buffer);
      return NULL;
    }
  }

  buffer[bytes_read] = '\0';
  fclose(file);
  return buffer;
}

int write_file(const char *file_name, const char *data) {
  if (file_name == NULL || data == NULL) {
    fprintf(stderr, "[ERROR] write_file: invalid NULL argument\n");
    return 1;
  }

  FILE *file = fopen(file_name, "w");
  if (file == NULL) {
    fprintf(stderr, "[ERROR] Failed to open '%s' for writing\n", file_name);
    return 1;
  }

  size_t data_len = strlen(data);
  if (data_len > 0) {
    size_t bytes_written = fwrite(data, 1, data_len, file);
    if (bytes_written < data_len) {
      fprintf(stderr, "[ERROR] Failed to write all bytes to '%s'\n", file_name);
      fclose(file);
      return 1;
    }
  }

  if (fclose(file) != 0) {
    fprintf(stderr, "[ERROR] Failed to close '%s' after writing\n", file_name);
    return 1;
  }

  return 0;
}
