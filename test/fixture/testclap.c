// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

/* A minimal CLAP instrument for tests: no audio inputs, one stereo output at a
   constant level, and one gain parameter from -60 to 12 dB. */

#include <clap/clap.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* features[] = { CLAP_PLUGIN_FEATURE_INSTRUMENT, NULL };
static const clap_plugin_descriptor_t descriptor = {
    CLAP_VERSION, "net.kushview.test.clap", "Test CLAP", "Kushview", "", "", "", "1", "", features
};

static bool CLAP_ABI plugin_init (const clap_plugin_t* p) { return true; }
static void CLAP_ABI plugin_destroy (const clap_plugin_t* p) { free ((void*) p); }
static bool CLAP_ABI plugin_activate (const clap_plugin_t* p, double rate, uint32_t min, uint32_t max) { return true; }
static bool CLAP_ABI plugin_start (const clap_plugin_t* p) { return true; }
static void CLAP_ABI plugin_noop (const clap_plugin_t* p) {}

static clap_process_status CLAP_ABI plugin_process (const clap_plugin_t* p, const clap_process_t* process)
{
    for (uint32_t c = 0; c < process->audio_outputs[0].channel_count; ++c)
        for (uint32_t i = 0; i < process->frames_count; ++i)
            process->audio_outputs[0].data32[c][i] = 0.25f;
    return CLAP_PROCESS_CONTINUE;
}

static uint32_t CLAP_ABI ports_count (const clap_plugin_t* p, bool is_input) { return is_input ? 0 : 1; }
static bool CLAP_ABI ports_get (const clap_plugin_t* p, uint32_t index, bool is_input, clap_audio_port_info_t* info)
{
    if (is_input || index != 0)
        return false;
    memset (info, 0, sizeof (*info));
    strcpy (info->name, "Out");
    info->flags = CLAP_AUDIO_PORT_IS_MAIN;
    info->channel_count = 2;
    info->port_type = CLAP_PORT_STEREO;
    info->in_place_pair = CLAP_INVALID_ID;
    return true;
}
static const clap_plugin_audio_ports_t ports = { ports_count, ports_get };

static uint32_t CLAP_ABI params_count (const clap_plugin_t* p) { return 1; }
static bool CLAP_ABI params_info (const clap_plugin_t* p, uint32_t index, clap_param_info_t* info)
{
    if (index != 0)
        return false;
    memset (info, 0, sizeof (*info));
    info->flags = CLAP_PARAM_IS_AUTOMATABLE;
    strcpy (info->name, "Gain");
    info->min_value = -60.0;
    info->max_value = 12.0;
    info->default_value = 0.0;
    return true;
}
static bool CLAP_ABI params_value (const clap_plugin_t* p, clap_id id, double* value)
{
    *value = 0.0;
    return id == 0;
}
static bool CLAP_ABI params_to_text (const clap_plugin_t* p, clap_id id, double value, char* text, uint32_t size)
{
    snprintf (text, size, "%.1f dB", value);
    return true;
}
static bool CLAP_ABI params_from_text (const clap_plugin_t* p, clap_id id, const char* text, double* value)
{
    char* end = NULL;
    *value = strtod (text, &end);
    return end != text;
}
static void CLAP_ABI params_flush (const clap_plugin_t* p, const clap_input_events_t* in, const clap_output_events_t* out) {}
static const clap_plugin_params_t params = {
    params_count, params_info, params_value, params_to_text, params_from_text, params_flush
};

static const void* CLAP_ABI plugin_extension (const clap_plugin_t* p, const char* id)
{
    if (strcmp (id, CLAP_EXT_AUDIO_PORTS) == 0)
        return &ports;
    if (strcmp (id, CLAP_EXT_PARAMS) == 0)
        return &params;
    return NULL;
}

static uint32_t CLAP_ABI factory_count (const clap_plugin_factory_t* f) { return 1; }
static const clap_plugin_descriptor_t* CLAP_ABI factory_descriptor (const clap_plugin_factory_t* f, uint32_t index)
{
    return index == 0 ? &descriptor : NULL;
}
static const clap_plugin_t* CLAP_ABI factory_create (const clap_plugin_factory_t* f, const clap_host_t* host, const char* id)
{
    const clap_plugin_t plugin = {
        &descriptor, NULL, plugin_init, plugin_destroy, plugin_activate, plugin_noop, plugin_start, plugin_noop, plugin_noop, plugin_process, plugin_extension, plugin_noop
    };
    clap_plugin_t* p = strcmp (id, descriptor.id) == 0 ? malloc (sizeof (*p)) : NULL;
    if (p != NULL)
        *p = plugin;
    return p;
}
static const clap_plugin_factory_t factory = { factory_count, factory_descriptor, factory_create };

static bool CLAP_ABI entry_init (const char* path) { return true; }
static void CLAP_ABI entry_deinit (void) {}
static const void* CLAP_ABI entry_factory (const char* id)
{
    return strcmp (id, CLAP_PLUGIN_FACTORY_ID) == 0 ? &factory : NULL;
}
CLAP_EXPORT const clap_plugin_entry_t clap_entry = { CLAP_VERSION, entry_init, entry_deinit, entry_factory };
