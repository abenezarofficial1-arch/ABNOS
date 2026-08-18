/*
 * ABN OS - status code helpers.
 */
#include <abn/status.h>

const char *abn_status_string(abn_status_t status)
{
    switch (status) {
    case ABN_OK:               return "ABN_OK";
    case ABN_ERROR:            return "ABN_ERROR";
    case ABN_INVALID_ARGUMENT: return "ABN_INVALID_ARGUMENT";
    case ABN_NOT_READY:        return "ABN_NOT_READY";
    case ABN_OUT_OF_MEMORY:    return "ABN_OUT_OF_MEMORY";
    case ABN_UNSUPPORTED:      return "ABN_UNSUPPORTED";
    case ABN_NOT_FOUND:        return "ABN_NOT_FOUND";
    default:                   return "ABN_UNKNOWN_STATUS";
    }
}
