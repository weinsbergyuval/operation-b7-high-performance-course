#include "emergency.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* A - copy value into a field only if it fits together with its '\0'. */
static int copy_field(char *dest, size_t capacity, const char *value)
{
    size_t length = strlen(value);

    if (length >= capacity)
        return 0;
    /* A - copy the text itself (not the pointer), including the '\0'. */
    memcpy(dest, value, length + 1);
    return 1;
}

int parse_launch_options(int argc, char *const argv[], LaunchOptions *out)
{
    /* A - remember which options we already saw, to catch duplicates. */
    int seen_device = 0;
    int seen_mode = 0;
    int seen_action = 0;
    int i;

    /* A - nowhere to write the result. */
    if (out == NULL)
        return 0;
    /* A - start empty, so every failure leaves empty strings. */
    memset(out, 0, sizeof(*out));

    /* A - program name + exactly 3 option/value pairs = 7. */
    if (argv == NULL || argc != 7)
        return 0;

    /* A - skip argv[0] (program name) and jump 2 each time: option, then its value. */
    for (i = 1; i < argc; i += 2) {
        /* A - i is at most 5, so i + 1 is at most 6 and never goes past argc. */
        const char *option = argv[i];
        const char *value = argv[i + 1];

        /* A - strcmp on NULL would crash. */
        if (option == NULL || value == NULL)
            goto fail;

        /* A - strcmp returns 0 when the two strings are equal. */
        if (strcmp(option, "--device") == 0) {
            /* A - fail on a duplicate, a wrong value, or a value that doesn't fit. */
            if (seen_device || strcmp(value, "BEERSHEVANATOR") != 0 ||
                !copy_field(out->device, sizeof(out->device), value))
                goto fail;
            seen_device = 1;
        } else if (strcmp(option, "--mode") == 0) {
            if (seen_mode || strcmp(value, "emergency") != 0 ||
                !copy_field(out->mode, sizeof(out->mode), value))
                goto fail;
            seen_mode = 1;
        } else if (strcmp(option, "--action") == 0) {
            if (seen_action || strcmp(value, "self-destruct") != 0 ||
                !copy_field(out->action, sizeof(out->action), value))
                goto fail;
            seen_action = 1;
        } else {
            /* A - unknown option. */
            goto fail;
        }
    }
    /* A - 3 rounds, 3 different options, no duplicates -> each one appeared exactly once. */
    return 1;

fail:
    /* A - some fields may already be copied, so clear them all again. */
    memset(out, 0, sizeof(*out));
    return 0;
}

/* A - a record is usable only if every field is in its legal range. */
static int record_is_valid(const AuthorizationRecord *record)
{
    return record->request_id > 0 && record->unit_id > 0 &&
           record->approver_id > 0 &&
           (record->approved == 0 || record->approved == 1) &&
           record->clearance >= 0 && record->clearance <= 5;
}

const AuthorizationRecord *find_authorization(const AuthorizationRecord *records, size_t count,
                                              int request_id, int unit_id, int required_clearance)
{
    size_t i;

    /* A - the search values themselves must be legal. */
    if (request_id <= 0 || unit_id <= 0 ||
        required_clearance < 0 || required_clearance > 5)
        return NULL;

    /* A - NULL is fine only with count == 0, and either way there is nothing to find. */
    if (records == NULL)
        return NULL;

    for (i = 0; i < count; i++) {
        /* A - pointer to the original record, not a copy. */
        const AuthorizationRecord *record = &records[i];

        /* A - skip broken records, even if their ids match. */
        if (!record_is_valid(record))
            continue;
        /* A - must be our request and our unit. */
        if (record->request_id != request_id || record->unit_id != unit_id)
            continue;
        /* A - must still be pending (not approved yet). */
        if (record->approved != 0)
            continue;
        /* A - the approver must have enough clearance. */
        if (record->clearance < required_clearance)
            continue;

        /* A - first record that passed everything. */
        return record;
    }
    return NULL;
}

/* A - true if '\0' appears inside the field, so reading it as a string stays in bounds. */
static int has_terminator(const char *field, size_t capacity)
{
    return memchr(field, '\0', capacity) != NULL;
}

/* A - an empty request owns nothing and every field is zero. */
static int request_is_empty(const EmergencyRequest *request)
{
    return request->request_id == 0 && request->unit_id == 0 &&
           request->authorization.request_id == 0 &&
           request->authorization.unit_id == 0 &&
           request->authorization.approver_id == 0 &&
           request->authorization.clearance == 0 &&
           request->authorization.approved == 0 &&
           request->device == NULL && request->steps == NULL &&
           request->mode[0] == '\0' && request->action[0] == '\0' &&
           request->step_count == 0;
}

int emergency_request_init(EmergencyRequest *dest,
                           const LaunchOptions *options,
                           const AuthorizationRecord *authorization,
                           const int *steps, size_t step_count)
{
    char *device_copy;
    int *steps_copy;
    size_t device_length;

    /* A - never overwrite a request that already owns memory (it would leak). */
    if (dest == NULL || !request_is_empty(dest))
        return 0;
    if (options == NULL || authorization == NULL || steps == NULL)
        return 0;
    /* A - between 1 and 8 steps. */
    if (step_count < 1 || step_count > 8)
        return 0;
    /* A - every option string must end inside its field before we use strlen/memcpy. */
    if (!has_terminator(options->device, sizeof(options->device)) ||
        !has_terminator(options->mode, sizeof(options->mode)) ||
        !has_terminator(options->action, sizeof(options->action)))
        return 0;

    device_length = strlen(options->device);
    /* A - device can't be empty. */
    if (device_length == 0)
        return 0;
    /* A - make sure step_count * sizeof(int) can't overflow. */
    if (step_count > SIZE_MAX / sizeof(*steps_copy))
        return 0;

    /* A - allocate into local variables first; dest is touched only after everything worked. */
    device_copy = malloc(device_length + 1);
    if (device_copy == NULL)
        return 0;
    memcpy(device_copy, options->device, device_length + 1);

    steps_copy = malloc(step_count * sizeof(*steps_copy));
    if (steps_copy == NULL) {
        /* A - second allocation failed: free the first one so nothing leaks. */
        free(device_copy);
        return 0;
    }
    memcpy(steps_copy, steps, step_count * sizeof(*steps_copy));

    /* A - ids come from the authorization record. */
    dest->request_id = authorization->request_id;
    dest->unit_id = authorization->unit_id;
    /* A - copy the whole record by value (even when approved == 0); we don't approve here. */
    dest->authorization = *authorization;
    dest->device = device_copy;
    /* A - mode/action are arrays inside the struct, so copy their contents. */
    memcpy(dest->mode, options->mode, sizeof(dest->mode));
    memcpy(dest->action, options->action, sizeof(dest->action));
    dest->steps = steps_copy;
    dest->step_count = step_count;
    return 1;
}

void emergency_request_free(EmergencyRequest *request)
{
    /* A - NULL is allowed and does nothing. */
    if (request == NULL)
        return;
    /* A - free(NULL) is safe, so an empty request is fine too. */
    free(request->device);
    free(request->steps);
    /* A - zero everything, so a second free is harmless and the request is empty again. */
    memset(request, 0, sizeof(*request));
}

int validate_emergency_request(const EmergencyRequest *request)
{
    const AuthorizationRecord *auth;

    /* A - nothing to check. */
    if (request == NULL)
        return 0;
    /* A - check pointers before reading through them. */
    if (request->device == NULL || request->steps == NULL)
        return 0;

    /* A - right device, mode and action. */
    if (strcmp(request->device, "BEERSHEVANATOR") != 0)
        return 0;
    /* A - mode/action must end inside their arrays before strcmp reads them. */
    if (!has_terminator(request->mode, sizeof(request->mode)) ||
        strcmp(request->mode, "emergency") != 0)
        return 0;
    if (!has_terminator(request->action, sizeof(request->action)) ||
        strcmp(request->action, "self-destruct") != 0)
        return 0;

    /* A - short name for the copied authorization record. */
    auth = &request->authorization;

    /* A - all ids must be positive. */
    if (request->request_id <= 0 || request->unit_id <= 0 ||
        auth->approver_id <= 0)
        return 0;
    /* A - the authorization must belong to this request and this unit. */
    if (auth->request_id != request->request_id ||
        auth->unit_id != request->unit_id)
        return 0;
    /* A - it must really be approved now. */
    if (auth->approved != 1)
        return 0;
    /* A - the approver must be an admin (clearance 4 or 5). */
    if (auth->clearance < M5_ADMIN_CLEARANCE || auth->clearance > 5)
        return 0;

    /* A - exactly 3 steps; check the count before reading steps[0..2]. */
    if (request->step_count != 3)
        return 0;
    /* A - the steps must be in this exact order: prepare, authorize, execute. */
    if (request->steps[0] != STEP_PREPARE_EMERGENCY ||
        request->steps[1] != STEP_REQUEST_AUTHORIZATION ||
        request->steps[2] != STEP_EXECUTE_COMMAND)
        return 0;

    /* A - every check passed. */
    return 1;
}
