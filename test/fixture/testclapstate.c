// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

/* A CLAP plugin for tests of saved state: one parameter from 0 to 10, and no
   audio. The value only changes through parameter events or a loaded state. */

#include <clap/clap.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    clap_plugin_t plugin;
    double value;
} instance_t;

static instance_t* self (const clap_plugin_t* p) { return p->plugin_data; }

static void read_events (const clap_plugin_t* p, const clap_input_events_t* in)
{
    for (uint32_t i = 0; i < in->size (in); ++i)
    {
        const clap_event_header_t* e = in->get (in, i);
        if (e->type == CLAP_EVENT_PARAM_VALUE)
            self (p)->value = ((const clap_event_param_value_t*) e)->value;
    }
}

static uint32_t CLAP_ABI params_count (const clap_plugin_t* p) { return 1; }
static bool CLAP_ABI params_info (const clap_plugin_t* p, uint32_t index, clap_param_info_t* info)
{
    if (index != 0)
        return false;
    memset (info, 0, sizeof (*info));
    info->flags = CLAP_PARAM_IS_AUTOMATABLE;
    strcpy (info->name, "Value");
    info->max_value = 10.0;
    return true;
}
static bool CLAP_ABI params_value (const clap_plugin_t* p, clap_id id, double* value)
{
    *value = self (p)->value;
    return id == 0;
}
static bool CLAP_ABI params_to_text (const clap_plugin_t* p, clap_id id, double value, char* text, uint32_t size) { return false; }
static bool CLAP_ABI params_from_text (const clap_plugin_t* p, clap_id id, const char* text, double* value) { return false; }
static void CLAP_ABI params_flush (const clap_plugin_t* p, const clap_input_events_t* in, const clap_output_events_t* out) { read_events (p, in); }
static const clap_plugin_params_t params = {
    params_count, params_info, params_value, params_to_text, params_from_text, params_flush
};

static bool CLAP_ABI state_save (const clap_plugin_t* p, const clap_ostream_t* stream)
{
    return stream->write (stream, &self (p)->value, sizeof (double)) == sizeof (double);
}
static bool CLAP_ABI state_load (const clap_plugin_t* p, const clap_istream_t* stream)
{
    return stream->read (stream, &self (p)->value, sizeof (double)) == sizeof (double);
}
static const clap_plugin_state_t state = { state_save, state_load };

static bool CLAP_ABI plugin_init (const clap_plugin_t* p) { return true; }
static void CLAP_ABI plugin_destroy (const clap_plugin_t* p) { free (self (p)); }
static bool CLAP_ABI plugin_activate (const clap_plugin_t* p, double rate, uint32_t min, uint32_t max) { return true; }
static bool CLAP_ABI plugin_start (const clap_plugin_t* p) { return true; }
static void CLAP_ABI plugin_noop (const clap_plugin_t* p) {}
static clap_process_status CLAP_ABI plugin_process (const clap_plugin_t* p, const clap_process_t* process)
{
    read_events (p, process->in_events);
    return CLAP_PROCESS_CONTINUE;
}
static const void* CLAP_ABI plugin_extension (const clap_plugin_t* p, const char* id)
{
    if (strcmp (id, CLAP_EXT_PARAMS) == 0)
        return &params;
    return strcmp (id, CLAP_EXT_STATE) == 0 ? &state : NULL;
}

static const char* features[] = { CLAP_PLUGIN_FEATURE_UTILITY, NULL };
static const clap_plugin_descriptor_t descriptor = {
    CLAP_VERSION, "net.kushview.test.clapstate", "Test CLAP State", "Kushview", "", "", "", "1", "", features
};

static uint32_t CLAP_ABI factory_count (const clap_plugin_factory_t* f) { return 1; }
static const clap_plugin_descriptor_t* CLAP_ABI factory_descriptor (const clap_plugin_factory_t* f, uint32_t index)
{
    return index == 0 ? &descriptor : NULL;
}
static const clap_plugin_t* CLAP_ABI factory_create (const clap_plugin_factory_t* f, const clap_host_t* host, const char* id)
{
    instance_t* i = strcmp (id, descriptor.id) == 0 ? calloc (1, sizeof (instance_t)) : NULL;
    if (i == NULL)
        return NULL;
    i->plugin.desc = &descriptor;
    i->plugin.plugin_data = i;
    i->plugin.init = plugin_init;
    i->plugin.destroy = plugin_destroy;
    i->plugin.activate = plugin_activate;
    i->plugin.deactivate = plugin_noop;
    i->plugin.start_processing = plugin_start;
    i->plugin.stop_processing = plugin_noop;
    i->plugin.reset = plugin_noop;
    i->plugin.process = plugin_process;
    i->plugin.get_extension = plugin_extension;
    i->plugin.on_main_thread = plugin_noop;
    return &i->plugin;
}
static const clap_plugin_factory_t factory = { factory_count, factory_descriptor, factory_create };

static bool CLAP_ABI entry_init (const char* path) { return true; }
static void CLAP_ABI entry_deinit (void) {}
static const void* CLAP_ABI entry_factory (const char* id)
{
    return strcmp (id, CLAP_PLUGIN_FACTORY_ID) == 0 ? &factory : NULL;
}
CLAP_EXPORT const clap_plugin_entry_t clap_entry = { CLAP_VERSION, entry_init, entry_deinit, entry_factory };
