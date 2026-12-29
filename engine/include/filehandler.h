#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

/*
 * Reads the entire file into a newly allocated, null-terminated heap buffer.
 * Caller owns the returned pointer and must call free().
 * Returns NULL on failure.
 */
char *read_file(const char *file_name);

/*
 * Writes a null-terminated string to file_name (creating or truncating it).
 * Returns 0 on success, or non-zero on failure.
 */
int write_file(const char *file_name, const char *data);

#endif
