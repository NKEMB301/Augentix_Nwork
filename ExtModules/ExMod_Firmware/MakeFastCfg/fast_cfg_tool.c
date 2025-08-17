#include "fast_cfg_make.h"
#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include "NkUtils/assert.h"
#include "NkEmbedded/stdlib.h"
#include "NkEmbedded/logv2.h"

#define OUTPUT_PATH_MAX 256

static void usage()
{
    fprintf(stderr, "make arc bin:  ./xx_tool [-m odm_file] [-d template_file] [-b output_arc_bin]\r\n");
    fprintf(stderr, "parse arc bin: ./xx_tool [-p parse_arc_bin]\r\n");
}

static int handle_make_arc(char *template_file, char * odm_file, char * output_arc_bin)
{
    if(NK_TRUE != nk_fastcfg_init(template_file, odm_file))
    {
        NK_LogV2()->error("nk_fastcfg_init fail!");
        return -1;
    }
    NK_EXPECT_VERBOSE_RETURN_VAL(strnlen(output_arc_bin, OUTPUT_PATH_MAX) > 0, -1);
    if(NK_TRUE != nk_fastcfg_make_bin(output_arc_bin))
    {
        NK_LogV2()->error("nk_fastcfg_make_bin fail!");
        return -1;
    }
    NK_LogV2()->info("nk_fastcfg_make_bin '%s' success! \n", output_arc_bin);
    return 0;
}

static int handle_parse_arc(char *arc_bin)
{
    if(NK_TRUE != nk_fastcfg_parse_arc_bin(arc_bin))
    {
        NK_LogV2()->error("nk_fastcfg_parse_arc_bin fail!");
        return -1;
    }
    return 0;
}

int main(int argc,char *argv[])
{
    char template_file[256] = {0}, odm_file[256] = {0}, output_arc_bin[256] = {0}, parse_arc_bin[256] = {0};
    const char *short_options = "b:p:m:d:";
    int option_index = 0, c = 0;
    int bMakeArc = 0, bParseArc = 0;
    struct option long_options[] = {
        {"output_arc_bin",      required_argument, NULL, 'b'},
        {"parse_arc_bin",       required_argument, NULL, 'p'},
        {"input_template_file", required_argument, NULL, 'm'},
        {"input_odm_file",      required_argument, NULL, 'd'}
    };


    NK_LogV2()->setLogLevel(NK_LOG_ALL);
    NK_LogV2()->setTerminalLevel(NK_LOG_ALL);

    while(-1 != (c = getopt_long(argc, argv, short_options, long_options, &option_index)))
    {
        switch(c)
        {
            case 'm':
                NK_EXPECT_VERBOSE_JUMP(optarg, _parse_fail);
                strncpy(template_file, optarg, sizeof(template_file) - 1);
                bMakeArc = 1;
                break;

            case 'd':
                NK_EXPECT_VERBOSE_JUMP(optarg, _parse_fail);
                strncpy(odm_file, optarg, sizeof(odm_file) - 1);
                bMakeArc = 1;
                break;

            case 'b':
                NK_EXPECT_VERBOSE_JUMP(optarg, _parse_fail);
                strncpy(output_arc_bin, optarg, sizeof(output_arc_bin) - 1);
                bMakeArc = 1;
                break;

            case 'p':
                NK_EXPECT_VERBOSE_JUMP(optarg, _parse_fail);
                strncpy(parse_arc_bin, optarg, sizeof(parse_arc_bin) - 1);
                bParseArc = 1;
                break;
        }
    }
    int i = 0;
    for(i = optind; i < argc; i++)
    {
        NK_LogV2()->warn("ignore invalid args: %s\n", argv[i]);
    }

    if(bMakeArc)
    {
        if(-1 == handle_make_arc(template_file, odm_file, output_arc_bin))
        {
            goto _parse_fail;
        }
    }
    if(bParseArc)
    {
        if(-1 == handle_parse_arc(parse_arc_bin))
        {
            goto _parse_fail;
        }
    }
    return 0;

_parse_fail:
    usage();
    exit(-1);
}
