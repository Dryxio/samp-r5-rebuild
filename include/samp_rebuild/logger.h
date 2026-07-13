#ifndef SAMP_REBUILD_LOGGER_H
#define SAMP_REBUILD_LOGGER_H

int samp_log_open(void *module_handle);
void samp_log_write(const char *format, ...);
void samp_log_close(void);

#endif
