/*
 * ABN OS - kernel-wide status codes.
 *
 * Every subsystem initialization routine returns an abn_status_t so that the
 * boot sequence can honestly report [ OK ] / [FAIL] per subsystem.
 */
#ifndef ABN_STATUS_H
#define ABN_STATUS_H

typedef enum {
    ABN_OK = 0,
    ABN_ERROR,
    ABN_INVALID_ARGUMENT,
    ABN_NOT_READY,
    ABN_OUT_OF_MEMORY,
    ABN_UNSUPPORTED,
    ABN_NOT_FOUND,
} abn_status_t;

const char *abn_status_string(abn_status_t status);

#endif /* ABN_STATUS_H */
