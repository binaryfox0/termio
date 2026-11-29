#ifndef FONT_DATA_H
#define FONT_DATA_H

#include <stdint.h>


#define FONT__ROW(row) \
    ((row[0] == '#')       | \
    ((row[2] == '#') << 1) | \
    ((row[4] == '#') << 2) | \
    ((row[6] == '#') << 3))

/* https://robey.lag.net/2010/01/23/tiny-monospace-font.html */
/* Tom Thumb New */
static const uint8_t font[256][6] =
{
    [' '] =
    {
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    ['!'] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['"'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    ['#'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['$'] =
    {
        FONT__ROW("  ####  "),
        FONT__ROW("####    "),
        FONT__ROW("  ####  "),
        FONT__ROW("####    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['%'] =
    {
        FONT__ROW("##      "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("    ##  "),
        FONT__ROW("        "),
    },
    ['&'] =
    {
        FONT__ROW("####    "),
        FONT__ROW("####    "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['\''] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    ['('] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    [')'] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("    ##  "),
        FONT__ROW("    ##  "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['*'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    ['+'] =
    {
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("######  "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    [','] =
    {
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("        "),
    },
    ['-'] =
    {
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    ['.'] =
    {
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['/'] =
    {
        FONT__ROW("    ##  "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("        "),
    },
    ['0'] =
    {
        FONT__ROW("  ####  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("####    "),
        FONT__ROW("        "),
    },
    ['1'] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("####    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['2'] =
    {
        FONT__ROW("####    "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['3'] =
    {
        FONT__ROW("####    "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("    ##  "),
        FONT__ROW("####    "),
        FONT__ROW("        "),
    },
    ['4'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("    ##  "),
        FONT__ROW("    ##  "),
        FONT__ROW("        "),
    },
    ['5'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("##      "),
        FONT__ROW("####    "),
        FONT__ROW("    ##  "),
        FONT__ROW("####    "),
        FONT__ROW("        "),
    },
    ['6'] =
    {
        FONT__ROW("  ####  "),
        FONT__ROW("##      "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['7'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("        "),
    },
    ['8'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['9'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("    ##  "),
        FONT__ROW("###     "),
        FONT__ROW("        "),
    },
    [':'] =
    {
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    [';'] =
    {
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("        "),
    },
    ['<'] =
    {
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("  ##    "),
        FONT__ROW("    ##  "),
        FONT__ROW("        "),
    },
    ['='] =
    {
        FONT__ROW("        "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    ['>'] =
    {
        FONT__ROW("##      "),
        FONT__ROW("  ##    "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("        "),
    },
    ['?'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['@'] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("##      "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['A'] = 
    {
        FONT__ROW("  ##    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['B'] =
    {
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("####    "),
        FONT__ROW("        "),
    },
    ['C'] =
    {
        FONT__ROW("  ####  "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['D'] =
    {
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("####    "),
        FONT__ROW("        "),
    },
    ['E'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("##      "),
        FONT__ROW("######  "),
        FONT__ROW("##      "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['F'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("##      "),
        FONT__ROW("######  "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("        "),
    },
    ['G'] =
    {
        FONT__ROW("  ####  "),
        FONT__ROW("##      "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['H'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['I'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['J'] =
    {
        FONT__ROW("    ##  "),
        FONT__ROW("    ##  "),
        FONT__ROW("    ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['K'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['L'] =
    {
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['M'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['N'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("######  "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['O'] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['P'] =
    {
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("####    "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("        "),
    },
    ['Q'] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['R'] =
    {
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['S'] =
    {
        FONT__ROW("  ####  "),
        FONT__ROW("##      "),
        FONT__ROW("  ##    "),
        FONT__ROW("    ##  "),
        FONT__ROW("####    "),
        FONT__ROW("        "),
    },
    ['T'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['U'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['V'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['W'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['X'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['Y'] =
    {
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['Z'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['['] =
    {
        FONT__ROW("######  "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['\\'] =
    {
        FONT__ROW("        "),
        FONT__ROW("##      "),
        FONT__ROW("  ##    "),
        FONT__ROW("    ##  "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    [']'] =
    {
        FONT__ROW("######  "),
        FONT__ROW("    ##  "),
        FONT__ROW("    ##  "),
        FONT__ROW("    ##  "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['^'] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    ['_'] =
    {
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['`'] =
    {
        FONT__ROW("##      "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
    ['a'] =
    {
        FONT__ROW("        "),
        FONT__ROW("####    "),
        FONT__ROW("  ####  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['b'] =
    {
        FONT__ROW("##      "),
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("####    "),
        FONT__ROW("        "),
    },
    ['c'] =
    {
        FONT__ROW("        "),
        FONT__ROW("  ####  "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['d'] =
    {
        FONT__ROW("    ##  "),
        FONT__ROW("  ####  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['e'] =
    {
        FONT__ROW("        "),
        FONT__ROW("  ####  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("####    "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['f'] =
    {
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("######  "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['g'] =
    {
        FONT__ROW("        "),
        FONT__ROW("  ####  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
    },
    ['h'] =
    {
        FONT__ROW("##      "),
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['i'] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['j'] =
    {
        FONT__ROW("    ##  "),
        FONT__ROW("        "),
        FONT__ROW("    ##  "),
        FONT__ROW("    ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ##    "),
    },
    ['k'] =
    {
        FONT__ROW("##      "),
        FONT__ROW("##  ##  "),
        FONT__ROW("####    "),
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['l'] =
    {
        FONT__ROW("####    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['m'] =
    {
        FONT__ROW("        "),
        FONT__ROW("######  "),
        FONT__ROW("######  "),
        FONT__ROW("######  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['n'] =
    {
        FONT__ROW("        "),
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['o'] =
    {
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['p'] =
    {
        FONT__ROW("        "),
        FONT__ROW("####    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("####    "),
        FONT__ROW("##      "),
    },
    ['q'] =
    {
        FONT__ROW("        "),
        FONT__ROW("  ####  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ####  "),
        FONT__ROW("    ##  "),
    },
    ['r'] =
    {
        FONT__ROW("        "),
        FONT__ROW("  ####  "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("##      "),
        FONT__ROW("        "),
    },
    ['s'] =
    {
        FONT__ROW("        "),
        FONT__ROW("  ####  "),
        FONT__ROW("####    "),
        FONT__ROW("  ####  "),
        FONT__ROW("####    "),
        FONT__ROW("        "),
    },
    ['t'] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("######  "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['u'] =
    {
        FONT__ROW("        "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['v'] =
    {
        FONT__ROW("        "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['w'] =
    {
        FONT__ROW("        "),
        FONT__ROW("##  ##  "),
        FONT__ROW("######  "),
        FONT__ROW("######  "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['x'] =
    {
        FONT__ROW("        "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("##  ##  "),
        FONT__ROW("        "),
    },
    ['y'] =
    {
        FONT__ROW("        "),
        FONT__ROW("##  ##  "),
        FONT__ROW("##  ##  "),
        FONT__ROW("  ####  "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
    },
    ['z'] =
    {
        FONT__ROW("        "),
        FONT__ROW("######  "),
        FONT__ROW("  ####  "),
        FONT__ROW("####    "),
        FONT__ROW("######  "),
        FONT__ROW("        "),
    },
    ['{'] =
    {
        FONT__ROW("  ####  "),
        FONT__ROW("  ##    "),
        FONT__ROW("##      "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ####  "),
        FONT__ROW("        "),
    },
    ['|'] =
    {
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
        FONT__ROW("  ##    "),
        FONT__ROW("  ##    "),
        FONT__ROW("        "),
    },
    ['}'] =
    {
        FONT__ROW("####    "),
        FONT__ROW("  ##    "),
        FONT__ROW("    ##  "),
        FONT__ROW("  ##    "),
        FONT__ROW("####    "),
        FONT__ROW("        "),
    },
    ['~'] =
    {
        FONT__ROW("  ####  "),
        FONT__ROW("####    "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
        FONT__ROW("        "),
    },
};

#endif /* FONT_DATA_H */