#include "samp_rebuild/launch_options.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_normal_client(void)
{
    SampLaunchOptions options;
    char error[128];
    int result;

    result = samp_launch_options_parse(
        "\"C:\\dev\\SAMP-CANDIDATE\\gta_sa.exe\" -c -n Dryxio -h 127.0.0.1 -p 7777",
        &options,
        error,
        sizeof(error)
    );
    assert(result == 1);
    assert(options.mode_c == 1);
    assert(options.mode_d == 0);
    assert(strcmp(options.host, "127.0.0.1") == 0);
    assert(strcmp(options.port, "7777") == 0);
    assert(strcmp(options.nickname, "Dryxio") == 0);
}

static void test_attached_values_and_optional_fields(void)
{
    SampLaunchOptions options;
    char error[128];
    int result;

    result = samp_launch_options_parse(
        "gta_sa.exe /c /nTester /hlocalhost /p65535 /l42 /zsecret /x",
        &options,
        error,
        sizeof(error)
    );
    assert(result == 1);
    assert(strcmp(options.nickname, "Tester") == 0);
    assert(options.value_l == 42);
    assert(options.has_value_l == 1);
    assert(options.has_value_z == 1);
    assert(options.unknown_switches == 1);
}

static void test_invalid_port(void)
{
    SampLaunchOptions options;
    char error[128];
    int result;

    result = samp_launch_options_parse(
        "gta_sa.exe -c -n Tester -h localhost -p 70000",
        &options,
        error,
        sizeof(error)
    );
    assert(result == 0);
    assert(strcmp(error, "port is outside 1..65535") == 0);
}

static void test_missing_mode(void)
{
    SampLaunchOptions options;
    char error[128];
    int result;

    result = samp_launch_options_parse(
        "gta_sa.exe -n Tester -h localhost -p 7777",
        &options,
        error,
        sizeof(error)
    );
    assert(result == 0);
    assert(strstr(error, "neither client") != NULL);
}

int main(void)
{
    test_normal_client();
    test_attached_values_and_optional_fields();
    test_invalid_port();
    test_missing_mode();
    puts("launch_options: PASS");
    return 0;
}
