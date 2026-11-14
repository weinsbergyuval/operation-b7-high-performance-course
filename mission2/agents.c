#include "agents.h"

//returns a pointer to an agent by his id
Agent *find_agent(Agent *agents, size_t count, int id)
{
    if (agents == NULL || count == 0) {
        return NULL;
    }
    for (Agent *p = agents; p < agents + count; p++) {
        if (p->id == id){
            return p;
        }
    }
    return NULL;
}

int copy_agents(Agent *dest, size_t capacity, const Agent *source, size_t count)
{
    if (count == 0) return 1;
    if (dest == NULL || source == NULL) return 0;
    if (count > capacity) return 0;
    for (size_t i = 0; i < count; i++) {
        const Agent *s = &source[i]; // pointer to source element i
        Agent *d = &dest[i]; // pointer to dest element i
        *d = *s; // copy the whole struct
    }
    return 1;
}

int update_agent(Agent *agent, AgentPatch patch)
{
    if (agent == NULL) return 0;
    if (patch.agent_id != agent->id) return 0;
    if (patch.new_clearance < 0 || patch.new_clearance > 5 || (patch.new_active != 0 && patch.new_active != 1)){
        return 0;
    }
    Agent updated = *agent;
    updated.clearance = patch.new_clearance;
    updated.active = patch.new_active;
    *agent = updated;

    return 1; 
}

int apply_patch(Agent *agents, size_t count, const AgentPatch *patch)
{
    if (agents == NULL || patch == NULL) return 0;
    Agent *a = find_agent(agents, count, patch->agent_id);
    if (a == NULL) return 0;
    
    return update_agent(a, *patch);
}

//helper for c - returns 1 if r is one of the known resources
static int is_valid_resource(int r)
{
    return r == BGU_CAMERAS || r == CONTROL_SYSTEM || r == AIR_SUPPORT ||
           r == EVIL_MORTY_PRIVATE_COMMS || r == SERVER_BACKUP || r == PORT_8080;
}


int classify_access(const Agent *agents, size_t count, const AccessEvent *event)
{
    // part 1 - validate the input and the event fields
    if (event == NULL) return ACCESS_INVALID;
    if (agents == NULL && count > 0) return ACCESS_INVALID;
    if (event->agent_id <= 0) return ACCESS_INVALID;
    if (!is_valid_resource(event->resource_id)) return ACCESS_INVALID;
    if (event->required_clearance < 0 || event->required_clearance > 5) return ACCESS_INVALID;
    if (event->granted != 0 && event->granted != 1) return ACCESS_INVALID;
    if (event->sequence < -1 || event->sequence > 7) return ACCESS_INVALID;
    if (event->encoded_symbol < -1 || event->encoded_symbol > 25) return ACCESS_INVALID;

    // part 2 - is the agent authorized
    int authorized = 0;
    if (agents != NULL){
        for (const Agent *p = agents; p < agents + count; p++) {
            if (p->id == event->agent_id) {
                authorized = p->active && (p->clearance >= event->required_clearance);
                break;
            }
        }
    }
    // part 3 - classify
    if (authorized && event->granted)   return ACCESS_OK;
    if (authorized && !event->granted)  return ACCESS_UNEXPECTED_DENIAL;
    if (!authorized && event->granted)  return ACCESS_UNAUTHORIZED_GRANTED;

    return ACCESS_DENIED;
}

//helper for d
static int fail_code(char *code, size_t capacity)
{
    if (code != NULL && capacity > 0) {
        code[0] = '\0';
    }
    return 0;
}

int recover_code(const Agent *agents, size_t agent_count, const AccessEvent *events, size_t event_count, char *code, size_t capacity)
{
    // validate input
    if (code == NULL || capacity < 9) return fail_code(code, capacity);
    if (events == NULL && event_count > 0) return fail_code(code, capacity);
    if (agents == NULL && agent_count > 0) return fail_code(code, capacity);

    char letters[8];
    int found[8] = {0}; // all 8 positions start as 0

    for (size_t i = 0; i < event_count; i++) {
        const AccessEvent *e = &events[i];

        // skip anything that isn't a valid code event
        if (e->agent_id != 67) continue;
        if (classify_access(agents, agent_count, e) != ACCESS_UNAUTHORIZED_GRANTED) continue;
        if (e->sequence < 0 || e->sequence > 7) continue;
        if (e->encoded_symbol < 0 || e->encoded_symbol > 25) continue;

        int pos = e->sequence;
        if (found[pos]) return fail_code(code, capacity); // already 1
        found[pos] = 1;
        letters[pos] = (char)('A' + ((e->encoded_symbol - pos + 26) % 26));
    }

    // every position must be filled
    for (int pos = 0; pos < 8; pos++) {
        if (!found[pos]) return fail_code(code, capacity);
    }

    // all good - write the code
    for (int pos = 0; pos < 8; pos++) {
        code[pos] = letters[pos];
    }
    code[8] = '\0';
    return 1;
}
