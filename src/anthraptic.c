/*
 * anthraptic - play a vibration on a Mac's Force Touch trackpad.
 *
 *     anthraptic <vibration> [strength]
 *     anthraptic list
 *
 * strength goes from 0 to 1 (default 0.85).
 *
 * The trackpad's motor is driven through MultitouchSupport, a private macOS
 * framework so a macOS update could break this. Every vibration is a rhythm
 * of short pulses: the 6 ms push that makes Apple's own trackpad click,
 * without the tones Apple adds to make the click audible.
 *
 * To add a vibration: write a function in the "Vibrations" section and add it
 * to the table below it.
 */

#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define DEFAULT_STRENGTH 0.85

/* The motor level of a pulse at full strength. Higher gets loud. */
#define MAX_LEVEL 0.6

/* ---- Trackpad ---------------------------------------------------------- */

/* MultitouchSupport functions, looked up when the program starts. */
static CFArrayRef (*MTDeviceCreateList)(void);
static int (*MTDeviceGetDeviceID)(void *device, uint64_t *id);
static CFTypeRef (*MTActuatorCreateFromDeviceID)(uint64_t id);
static int (*MTActuatorOpen)(CFTypeRef actuator);
static int (*MTActuatorClose)(CFTypeRef actuator);
static CFTypeRef (*MTActuationCreateFromDictionary)(CFDictionaryRef waveform, int32_t unused);
static int (*MTActuationActuate)(CFTypeRef actuation, CFTypeRef actuator, uint32_t unused,
                                 float level, float unused2);

static CFTypeRef actuator;
static double strength = DEFAULT_STRENGTH;

static int load_framework(void)
{
    void *lib = dlopen("/System/Library/PrivateFrameworks/MultitouchSupport.framework/MultitouchSupport", RTLD_NOW);
    if (!lib)
        return 0;

    MTDeviceCreateList = dlsym(lib, "MTDeviceCreateList");
    MTDeviceGetDeviceID = dlsym(lib, "MTDeviceGetDeviceID");
    MTActuatorCreateFromDeviceID = dlsym(lib, "MTActuatorCreateFromDeviceID");
    MTActuatorOpen = dlsym(lib, "MTActuatorOpen");
    MTActuatorClose = dlsym(lib, "MTActuatorClose");
    MTActuationCreateFromDictionary = dlsym(lib, "MTActuationCreateFromDictionary");
    MTActuationActuate = dlsym(lib, "MTActuationActuate");

    return MTDeviceCreateList && MTDeviceGetDeviceID && MTActuatorCreateFromDeviceID && MTActuatorOpen &&
           MTActuatorClose && MTActuationCreateFromDictionary && MTActuationActuate;
}

/* Opens the motor of the first trackpad that has one. */
static int open_trackpad(void)
{
    CFArrayRef devices = MTDeviceCreateList();
    if (!devices)
        return 0;

    for (CFIndex i = 0; i < CFArrayGetCount(devices) && !actuator; i++)
    {
        uint64_t id;
        if (MTDeviceGetDeviceID((void *)CFArrayGetValueAtIndex(devices, i), &id) != 0)
            continue;

        CFTypeRef candidate = MTActuatorCreateFromDeviceID(id);
        if (!candidate)
            continue; /* no motor */
        if (MTActuatorOpen(candidate) == 0)
            actuator = candidate;
        else
            CFRelease(candidate);
    }

    CFRelease(devices);
    return actuator != NULL;
}

static void close_trackpad(void)
{
    MTActuatorClose(actuator);
    CFRelease(actuator);
}

static void set_number(CFMutableDictionaryRef dict, CFStringRef key, double value)
{
    CFNumberRef number = CFNumberCreate(NULL, kCFNumberDoubleType, &value);
    CFDictionarySetValue(dict, key, number);
    CFRelease(number);
}

/* Fires one pulse right now. `level` goes from 0 to 1. */
static void pulse(double level)
{
    level *= strength * MAX_LEVEL;
    if (level <= 0)
        return;

    /* Same shape as the base of Apple's click: a 6 ms Gaussian push. */
    CFMutableDictionaryRef base = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks,
                                                            &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(base, CFSTR("Type"), CFSTR("Gaussian"));
    set_number(base, CFSTR("Amplitude"), 20);
    set_number(base, CFSTR("DurationMS"), 6);

    CFMutableDictionaryRef waveform = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks,
                                                                &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(waveform, CFSTR("BaseWaveform"), base);

    CFTypeRef actuation = MTActuationCreateFromDictionary(waveform, 0);
    if (actuation)
    {
        MTActuationActuate(actuation, actuator, 0, (float)level, 0);
        CFRelease(actuation);
    }

    CFRelease(waveform);
    CFRelease(base);
}

/* ---- Building blocks --------------------------------------------------- */

static void pause_ms(double ms)
{
    usleep((useconds_t)(ms * 1000));
}

/* One pulse, then wait for it to finish. */
static void tap(double level)
{
    pulse(level);
    pause_ms(6);
}

/* Three pulses 10 ms apart: feels like one heavier knock, not louder. */
static void knock(double level)
{
    tap(level);
    pause_ms(4);
    tap(level);
    pause_ms(4);
    tap(level);
}

/* ---- Vibrations -------------------------------------------------------- */
/* Taps closer than about 20 ms blur into a buzz you feel as one vibration. */

static void swell(void)
{
    for (int i = 0; i < 15; i++)
    {
        double x = i / 14.0;
        tap(0.6 + 0.4 * (1 - fabs(2 * x - 1))); /* 0.6 -> 1 -> 0.6 */
        pause_ms(20);
    }
}

static void phone(void)
{
    for (int buzz = 0; buzz < 2; buzz++)
    {
        for (int i = 0; i < 10; i++)
        {
            tap(1);
            pause_ms(12);
        }
        pause_ms(200);
    }
}

static void knock_knock(void)
{
    knock(1);
    pause_ms(160);
    knock(0.85);
    pause_ms(450);
    knock(1);
    pause_ms(160);
    knock(0.85);
}

static void triplets(void)
{
    for (int i = 0; i < 3; i++)
    {
        tap(0.8);
        pause_ms(80);
        tap(0.9);
        pause_ms(80);
        tap(1);
        pause_ms(220);
    }
}

static void ramp_up(void)
{
    /* Taps get closer together and stronger until they blur into a buzz. */
    for (double t = 0; t < 800;)
    {
        double x = t / 800;
        double gap = 15 + 105 * (1 - x) * (1 - x);
        tap(0.4 + 0.6 * x);
        pause_ms(gap);
        t += 6 + gap;
    }
}

static void ramp_down(void)
{
    /* The opposite: a strong buzz that slows into separate, fading taps. */
    for (double t = 0; t < 800;)
    {
        double x = t / 800;
        double gap = 15 + 105 * x * x;
        tap(1 - 0.6 * x);
        pause_ms(gap);
        t += 6 + gap;
    }
}

static void long_buzz(void)
{
    for (int i = 0; i < 27; i++)
    {
        double x = i / 26.0;
        double level = 1;
        if (x < 0.1)
            level = 0.6 + 0.4 * x / 0.1; /* quick rise */
        else if (x > 0.75)
            level = 1 - 0.6 * (x - 0.75) / 0.25; /* gentle fade */
        tap(level);
        pause_ms(20);
    }
}

static void slow_clicks(void)
{
    for (int i = 0; i < 5; i++)
    {
        tap(1);
        if (i < 4)
            pause_ms(800);
    }
}

static void bounce(void)
{
    /* A ball dropped on a table: each knock comes sooner and softer. */
    double gap = 320, level = 1;
    for (int i = 0; i < 7; i++)
    {
        knock(level);
        pause_ms(gap);
        gap *= 0.68;
        level *= 0.88;
    }
}

static void drumroll(void)
{
    for (int i = 0; i < 16; i++)
    {
        tap(0.55 + 0.45 * i / 15);
        pause_ms(16);
    }
    pause_ms(100);
    knock(1);
}

static const struct
{
    const char *name;
    void (*play)(void);
    const char *description;
} vibrations[] = {
    {"swell", swell, "one smooth buzz that swells and fades"},
    {"phone", phone, "bzz bzz, like a phone on silent"},
    {"knock-knock", knock_knock, "two heavy knocks, a pause, two more"},
    {"triplets", triplets, "quick triplets getting stronger, 3 times"},
    {"ramp-up", ramp_up, "taps that speed up into a buzz"},
    {"ramp-down", ramp_down, "a buzz that slows into fading taps"},
    {"long-buzz", long_buzz, "one steady buzz"},
    {"slow-clicks", slow_clicks, "5 slow clicks, 0.8 s apart"},
    {"bounce", bounce, "a dropped ball: knocks coming faster and softer"},
    {"drumroll", drumroll, "a fast roll, then one heavy knock"},
};

#define VIBRATION_COUNT (int)(sizeof vibrations / sizeof vibrations[0])

/* ---- Main -------------------------------------------------------------- */

static void usage(void)
{
    fprintf(stderr, "usage: anthraptic <vibration> [strength 0-1]\n"
                    "       anthraptic list\n");
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        usage();
        return 2;
    }

    if (strcmp(argv[1], "list") == 0)
    {
        for (int i = 0; i < VIBRATION_COUNT; i++)
            printf("%-12s %s\n", vibrations[i].name, vibrations[i].description);
        return 0;
    }

    int chosen = -1;
    for (int i = 0; i < VIBRATION_COUNT; i++)
        if (strcmp(argv[1], vibrations[i].name) == 0)
            chosen = i;
    if (chosen < 0)
    {
        fprintf(stderr, "anthraptic: no vibration called \"%s\" (see: anthraptic list)\n", argv[1]);
        return 2;
    }

    if (argc > 2)
    {
        strength = atof(argv[2]);
        if (strength < 0)
            strength = 0;
        if (strength > 1)
            strength = 1;
    }

    if (!load_framework())
    {
        fprintf(stderr, "anthraptic: this macOS doesn't have the trackpad functions it needs\n");
        return 1;
    }
    if (!open_trackpad())
    {
        fprintf(stderr, "anthraptic: no Force Touch trackpad found\n");
        return 1;
    }

    vibrations[chosen].play();
    pause_ms(20); /* let the last pulse finish */

    close_trackpad();
    return 0;
}
