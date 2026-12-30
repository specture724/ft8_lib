#include "pack.h"

#include "text.h"

#include <stdint.h>
#include <string.h>
#include <stdio.h>

namespace ft8 {

// TODO: This is wasteful, should figure out something more elegant
const char A0[] = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+-./?";
const char A1[] = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
const char A2[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
const char A3[] = "0123456789";
const char A4[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ";


// Pack a special token, a 22-bit hash code, or a valid base call 
// into a 28-bit integer.
int32_t pack28(const char *callsign, char& suffix) {
    constexpr int32_t NTOKENS = 2063592L;
    constexpr int32_t MAX22   = 4194304L;

    // Check for special tokens first
    suffix = 0;
    if (strncmp(callsign, "DE ", 3) == 0) return 0;
    if (strncmp(callsign, "QRZ ", 4) == 0) return 1;
    if (strncmp(callsign, "CQ ", 3) == 0) return 2;

    // TODO: Check for <...> callsign
    // if(text(1:1).eq.'<')then
    //   call save_hash_call(text,n10,n12,n22)   !Save callsign in hash table
    //   n28=NTOKENS + n22

    char c6[6] = {' ', ' ', ' ', ' ', ' ', ' '};

    size_t length = strcspn(callsign, " ");
    // 仅剥离完整的末尾后缀，保留原始字段边界。
    if (length >= 5 && callsign[length - 2] == '/' &&
        (callsign[length - 1] == 'P' || callsign[length - 1] == 'R')) {
        suffix = callsign[length - 1];
        length -= 2;
    }
    if (length < 3) return -1;

    // Copy callsign to 6 character buffer
    if (length >= 4 && starts_with(callsign, "3DA0") && length <= 7) {
        // Work-around for Swaziland prefix: 3DA0XYZ -> 3D0XYZ
        memcpy(c6, "3D0", 3);
        memcpy(c6 + 3, callsign + 4, length - 4);
    }
    else if (starts_with(callsign, "3X") && is_letter(callsign[2]) && length <= 7) {
        // Work-around for Guinea prefixes: 3XA0XYZ -> QA0XYZ
        memcpy(c6, "Q", 1);
        memcpy(c6 + 1, callsign + 2, length - 2);
    }
    else {
        if (is_digit(callsign[2]) && length <= 6) {
            // AB0XYZ
            memcpy(c6, callsign, length);
        }
        else if (is_digit(callsign[1]) && length <= 5) {
            // A0XYZ -> " A0XYZ"
            memcpy(c6 + 1, callsign, length);
        }
    }

    // Check for standard callsign
    int i0, i1, i2, i3, i4, i5;
    if ((i0 = char_index(A1, c6[0])) >= 0 && (i1 = char_index(A2, c6[1])) >= 0 &&
        (i2 = char_index(A3, c6[2])) >= 0 && (i3 = char_index(A4, c6[3])) >= 0 &&
        (i4 = char_index(A4, c6[4])) >= 0 && (i5 = char_index(A4, c6[5])) >= 0) 
    {
        //printf("Pack28: idx=[%d, %d, %d, %d, %d, %d]\n", i0, i1, i2, i3, i4, i5);
        // This is a standard callsign
        int32_t n28 = i0;
        n28 = n28 * 36 + i1;
        n28 = n28 * 10 + i2;
        n28 = n28 * 27 + i3;
        n28 = n28 * 27 + i4;
        n28 = n28 * 27 + i5;
        //printf("Pack28: n28=%d (%04xh)\n", n28, n28);
        return NTOKENS + MAX22 + n28;
    }

    //char text[13];

    //if (length > 13) return -1;

    // TODO:
    // Treat this as a nonstandard callsign: compute its 22-bit hash
    // call save_hash_call(text,n10,n12,n22)   !Save callsign in hash table
    // n28=NTOKENS + n22

    // n28=iand(n28,ishft(1,28)-1)
    return -1;
}


// Check if a string could be a valid standard callsign or a valid
// compound callsign.
// Return base call "bc" and a logical "cok" indicator.
bool chkcall(const char *call, char *bc) {
    int length = strlen(call);   // n1=len_trim(w)
    if (length > 11) return false;
    if (0 != strchr(call, '.')) return false;
    if (0 != strchr(call, '+')) return false;
    if (0 != strchr(call, '-')) return false;
    if (0 != strchr(call, '?')) return false;
    if (length > 6 && 0 != strchr(call, '/')) return false;

    // TODO: implement suffix parsing (or rework?)
  //bc=w(1:6)
  //i0=char_index(w,'/')
  //if(max(i0-1,n1-i0).gt.6) go to 100      !Base call must be < 7 characters
  //if(i0.ge.2 .and. i0.le.n1-1) then       !Extract base call from compound call
  //   if(i0-1.le.n1-i0) bc=w(i0+1:n1)//'   '
  //   if(i0-1.gt.n1-i0) bc=w(1:i0-1)//'   '

    return true;
}


uint16_t packgrid(const char *grid4) {
    constexpr uint16_t MAXGRID4 = 32400;

    if (grid4 == 0) {
        // Two callsigns only, no report/grid
        return MAXGRID4 + 1;
    }

    // Take care of special cases
    if (equals(grid4, "RRR")) return MAXGRID4 + 2;
    if (equals(grid4, "RR73")) return MAXGRID4 + 3;
    if (equals(grid4, "73")) return MAXGRID4 + 4;

    // Check for standard 4 letter grid
    if (in_range(grid4[0], 'A', 'R') && 
        in_range(grid4[1], 'A', 'R') &&
        is_digit(grid4[2]) && is_digit(grid4[3])) 
    {
        //if (w(3).eq.'R ') ir=1
        uint16_t igrid4 = (grid4[0] - 'A');
        igrid4 = igrid4 * 18 + (grid4[1] - 'A');
        igrid4 = igrid4 * 10 + (grid4[2] - '0');
        igrid4 = igrid4 * 10 + (grid4[3] - '0');
        return igrid4;
    }

    // Parse report: +dd / -dd / R+dd / R-dd
    // TODO: check the range of dd
    if (grid4[0] == 'R') {
        int dd = dd_to_int(grid4 + 1, 3);
        uint16_t irpt = 35 + dd;
        return (MAXGRID4 + irpt) | 0x8000;  // ir = 1
    }
    else {
        int dd = dd_to_int(grid4, 3);
        uint16_t irpt = 35 + dd;
        return (MAXGRID4 + irpt);           // ir = 0
    }

    return MAXGRID4 + 1;
}

// 无网格的便携呼叫使用类型 4。呼号右对齐，计算哈希时向右补空格。
static void pack_portable_cq(const char *call, uint8_t *b77) {
    uint64_t n58 = 0;
    size_t length = strlen(call);
    for (size_t i = 0; i < length; ++i)
        n58 = n58 * 38 + nchar(call[i], 5);
    uint64_t padded = n58;
    for (size_t i = length; i < 11; ++i) padded *= 38;
    uint16_t n12 = (padded * 47055833459ULL) >> 52;

    b77[0] = n12 >> 4;
    b77[1] = (n12 << 4) | (n58 >> 54);
    for (int i = 2; i <= 7; ++i) b77[i] = n58 >> (62 - 8 * i);
    b77[8] = n58 << 2;
    b77[9] = (1 << 6) | (4 << 3); // CQ 标志和消息类型
}

// 区分可回退到自由文本的输入和会丢失信息的结构化消息。
constexpr int INVALID_MESSAGE = -2;

int pack77_1(const char *msg, uint8_t *b77) {
    // Locate the first delimiter
    const char *s1 = strchr(msg, ' ');
    if (s1 == 0) return -1;

    // CQ DX 是一个特殊呼号，字母按 27 进制右对齐。
    char suffix1 = 0, suffix2 = 0;
    int32_t n28a;
    n28a = pack28(msg, suffix1);
    bool directed = false;
    if (n28a == 2) {
        const char *field = s1 + 1;
        const size_t len = strcspn(field, " ");
        // 定向呼叫使用三位数字或一至四个字母。
        if (field[len] == ' ' && len >= 1 && len <= 4) {
            if (len == 3 && strspn(field, A3) == len) {
                n28a = 3 + 100 * (field[0]-'0') + 10 * (field[1]-'0') + field[2]-'0';
                directed = true;
            } else if (strspn(field, A4+1) == len) {
                int code = 0;
                for (size_t i = 0; i < len; ++i)
                    code = 27 * code + char_index(A4, field[i]);
                n28a = 1003 + code;
                directed = true;
            }
            if (directed) s1 = field + len;
        }
    }
    int32_t n28b = pack28(s1 + 1, suffix2);
    
    if (n28a < 0 || n28b < 0) return -1;

    uint16_t igrid4;

    // Locate the second delimiter
    const char *s2 = strchr(s1 + 1, ' ');
    if (!s2 && suffix2) {
        if (directed) return -1;
        if (n28a != 2) return INVALID_MESSAGE;
        pack_portable_cq(s1 + 1, b77);
        return 0;
    }
    if (s2 != 0) {
        igrid4 = packgrid(s2 + 1);
    }
    else {
        // Two callsigns, no grid/report
        igrid4 = packgrid(0);
    }

    // 两个呼号共用后缀类型，各有一位标记是否带后缀。
    if (suffix1 && suffix2 && suffix1 != suffix2) return INVALID_MESSAGE;
    uint8_t i3 = (suffix1 == 'P' || suffix2 == 'P') ? 2 : 1;
    n28a = (n28a << 1) | (suffix1 != 0);
    n28b = (n28b << 1) | (suffix2 != 0);

    // Pack into (28 + 1) + (28 + 1) + (1 + 15) + 3 bits
    // write(c77,1000) n28a,ipa,n28b,ipb,ir,igrid4,i3
    // 1000 format(2(b28.28,b1),b1,b15.15,b3.3)  

    b77[0] = (n28a >> 21);
    b77[1] = (n28a >> 13);
    b77[2] = (n28a >> 5);
    b77[3] = (uint8_t)((uint32_t)n28a << 3) | (uint8_t)(n28b >> 26);
    b77[4] = (n28b >> 18);
    b77[5] = (n28b >> 10);
    b77[6] = (n28b >> 2);
    b77[7] = (uint8_t)((uint32_t)n28b << 6) | (uint8_t)(igrid4 >> 10);
    b77[8] = (igrid4 >> 2);
    b77[9] = (uint8_t)(igrid4 << 6) | (uint8_t)(i3 << 3);

    return 0;
}


void packtext77(const char *text, uint8_t *b77) {
    int length = strlen(text);

    // Skip leading and trailing spaces
    while (*text == ' ' && *text != 0) {
        ++text;
        --length;
    }
    while (length > 0 && text[length - 1] == ' ') {
        --length;
    }

    // Clear the first 72 bits representing a long number
    for (int i = 0; i < 9; ++i) {
        b77[i] = 0;
    }

    // Now express the text as base-42 number stored 
    // in the first 72 bits of b77
    for (int j = 0; j < 13; ++j) {
        // Multiply the long integer in b77 by 42
        uint16_t x = 0;
        for (int i = 8; i >= 0; --i) {
            x += b77[i] * (uint16_t)42;
            b77[i] = (x & 0xFF);
            x >>= 8;
        }

        // Get the index of the current char
        if (j < length) {
            int q = char_index(A0, text[j]);
            x = (q > 0) ? q : 0;
        }
        else {
            x = 0;
        }
        // Here we double each added number in order to have the result multiplied
        // by two as well, so that it's a 71 bit number left-aligned in 72 bits (9 bytes)
        x <<= 1;

        // Now add the number to our long number
        for (int i = 8; i >= 0; --i) {
            if (x == 0) break;
            x += b77[i];
            b77[i] = (x & 0xFF);
            x >>= 8;
        }
    }

    // Set n3=0 (bits 71..73) and i3=0 (bits 74..76)
    b77[8] &= 0xFE;
    b77[9] &= 0x00;
}


int pack77(const char *msg, uint8_t *c77) {
    // Check Type 1 (Standard 77-bit message) or Type 2, with optional "/P"
    int result = pack77_1(msg, c77);
    if (result == 0 || result == INVALID_MESSAGE) return result;

    // TODO:
    // Check 0.5 (telemetry)
    // i3=0 n3=5 write(c77,1006) ntel,n3,i3 1006 format(b23.23,2b24.24,2b3.3)

    // Check Type 4 (One nonstandard call and one hashed call)
    // pack77_4(nwords,w,i3,n3,c77)

    // Default to free text
    // i3=0 n3=0
    packtext77(msg, c77);
    return 0;
}

};  // namespace

#ifdef UNIT_TEST

#include <iostream>

using namespace std;

bool test1() {
    const char *inputs[] = {
        "",
        " ",
        "ABC",
        "A9",
        "L9A",
        "L7BC",
        "L0ABC",
        "LL3JG",
        "LL3AJG",
        "CQ ",
        0
    };

    for (int i = 0; inputs[i]; ++i) {
        int32_t result = ft8_v2::pack28(inputs[i]);
        printf("pack28(\"%s\") = %d\n", inputs[i], result);
    }

    return true;
}

bool test2() {
    const char *inputs[] = {
        "CQ LL3JG",
        "CQ LL3JG KO26",
        "L0UAA LL3JG KO26",
        "L0UAA LL3JG +02",
        "L0UAA LL3JG RRR",
        "L0UAA LL3JG 73",
        0
    };

    for (int i = 0; inputs[i]; ++i) {
        uint8_t result[10];
        int rc = ft8_v2::pack77_1(inputs[i], result);
        printf("pack77_1(\"%s\") = %d\t[", inputs[i], rc);
        for (int j = 0; j < 10; ++j) {
            printf("%02x ", result[j]);
        }
        printf("]\n");
    }

    return true;
}

int main() {
    test1();
    test2();
    return 0;
}

#endif
