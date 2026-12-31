#include "pch.h"
#include "parse_msg.h"

/***
 *
 *  Copyright (c) 1996-2002, Valve LLC. All rights reserved.
 *
 *  This product contains software technology licensed from Id
 *  Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *  All Rights Reserved.
 *
 *   Use, distribution, and modification of this source code and/or resulting
 *   object code is restricted to non-commercial enhancements to products from
 *   Valve LLC.  All other use, distribution, or modification is prohibited
 *   without written permission from Valve LLC.
 *
 ****/
//
//  parsemsg.cpp
//
using byte = unsigned char;

static byte *read_buffer;
static int read_size;
static int read_index;
static int bad_read;

auto READ_OK() -> int { return (bad_read != 0) ? 0 : 1; }

void BEGIN_READ(void *buf, int size) {
    read_index = 0;
    bad_read = 0;
    read_size = size;
    read_buffer = static_cast<byte *>(buf);
}


auto READ_CHAR() -> int {
    int c;

    if (read_index + 1 > read_size) {
        bad_read = 1;
        return -1;
    }

    // GoldSrc READ_CHAR stays signed. Do not switch to unsigned without checking message bytes.
    c = static_cast<int>(static_cast<signed char>(read_buffer[read_index])); // NOLINT(bugprone-signed-char-misuse)
    read_index++;

    return c;
}

auto READ_BYTE() -> int {
    int c;

    if (read_index + 1 > read_size) {
        bad_read = 1;
        return -1;
    }

    c = static_cast<unsigned char>(read_buffer[read_index]);
    read_index++;

    return c;
}

auto READ_SHORT() -> int {
    int c;

    if (read_index + 2 > read_size) {
        bad_read = 1;
        return -1;
    }

    c = static_cast<short>(read_buffer[read_index] + (read_buffer[read_index + 1] << 8));

    read_index += 2;

    return c;
}

auto READ_WORD() -> int { return READ_SHORT(); }


auto READ_LONG() -> int {
    int c;

    if (read_index + 4 > read_size) {
        bad_read = 1;
        return -1;
    }

    c = read_buffer[read_index] + (read_buffer[read_index + 1] << 8) + (read_buffer[read_index + 2] << 16) +
        (read_buffer[read_index + 3] << 24);

    read_index += 4;

    return c;
}

auto READ_FLOAT() -> float {
    union {
        byte b[4]; // NOLINT(modernize-avoid-c-arrays)
        float f;
        int l;
    } dat;

    dat.b[0] = read_buffer[read_index];
    dat.b[1] = read_buffer[read_index + 1];
    dat.b[2] = read_buffer[read_index + 2];
    dat.b[3] = read_buffer[read_index + 3];
    read_index += 4;

    //  dat.l = LittleLong (dat.l);

    return dat.f;
}

auto READ_STRING() -> char * {
    static char string[2048]; // NOLINT(modernize-avoid-c-arrays)
    int l;
    int c;

    string[0] = 0;

    l = 0;
    do {
        if (read_index + 1 > read_size) {
            break; // no more characters
        }

        c = READ_CHAR();
        if (c == -1 || c == 0) {
            break;
        }
        string[l] = static_cast<char>(c);
        l++;
    } while (l < sizeof(string) - 1);

    string[l] = 0;

    return string;
}

auto READ_COORD() -> float { return static_cast<float>(READ_SHORT() * (1.0 / 8)); }

auto READ_ANGLE() -> float { return static_cast<float>(READ_CHAR() * (360.0 / 256)); }

auto READ_HIRESANGLE() -> float { return static_cast<float>(READ_SHORT() * (360.0 / 65536)); }
