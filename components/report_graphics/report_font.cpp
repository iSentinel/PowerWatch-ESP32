#include "report_font.hpp"

namespace powerwatch::graphics {
ReportGlyph report_glyph(char32_t c) {
    switch(c) {
    case U'0': return {14,17,19,21,25,17,14};
    case U'1': return {4,12,4,4,4,4,14};
    case U'2': return {14,17,1,2,4,8,31};
    case U'3': return {30,1,1,14,1,1,30};
    case U'4': return {2,6,10,18,31,2,2};
    case U'5': return {31,16,16,30,1,1,30};
    case U'6': return {14,16,16,30,17,17,14};
    case U'7': return {31,1,2,4,8,8,8};
    case U'8': return {14,17,17,14,17,17,14};
    case U'9': return {14,17,17,15,1,1,14};
    case U'А': return {14,17,17,31,17,17,17};
    case U'В': return {30,17,17,30,17,17,30};
    case U'Г': return {31,16,16,16,16,16,16};
    case U'Д': return {14,10,10,10,17,31,17};
    case U'Е': return {31,16,16,30,16,16,31};
    case U'Є': return {14,17,16,30,16,17,14};
    case U'І': return {14,4,4,4,4,4,14};
    case U'И': return {17,17,19,21,25,17,17};
    case U'К': return {17,18,20,24,20,18,17};
    case U'Л': return {7,9,9,9,9,9,17};
    case U'М': return {17,27,21,21,17,17,17};
    case U'Н': return {17,17,17,31,17,17,17};
    case U'О': return {14,17,17,17,17,17,14};
    case U'П': return {31,17,17,17,17,17,17};
    case U'Р': return {30,17,17,30,16,16,16};
    case U'С': return {14,17,16,16,16,17,14};
    case U'Т': return {31,4,4,4,4,4,4};
    case U'У': return {17,17,17,15,1,17,14};
    case U'Ф': return {4,14,21,21,14,4,4};
    case U'Х': return {17,17,10,4,10,17,17};
    case U'Ч': return {17,17,17,15,1,1,1};
    case U'З': return {14,17,1,6,1,17,14};
    case U'Ш': return {21,21,21,21,21,21,31};
    case U'Ц': return {17,17,17,17,17,31,1};
    case U'Ь': return {16,16,16,30,17,17,30};
    case U'Я': return {15,17,17,15,5,9,17};
    case U'Й': return {10,4,17,19,21,25,17};
    case U'Ю': return {18,21,21,29,21,21,18};
    case U'Ж': return {21,21,14,4,14,21,21};
    case U'Y': return {17,17,10,4,4,4,4};
    case U'A': return {14,17,17,31,17,17,17};
    case U'S': return {14,17,16,14,1,17,14};
    case U'N': return {17,25,21,19,17,17,17};
    case U'O': return {14,17,17,17,17,17,14};
    case U'+': return {0,4,4,31,4,4,0};
    case U'L': return {16,16,16,16,16,16,31};
    case U'-': return {0,0,0,31,0,0,0};
    case U':': return {0,12,12,0,12,12,0};
    case U'.': return {0,0,0,0,0,12,12};
    case U' ': return {};
    default: return {31,17,1,6,4,0,4};
    }
}
}
