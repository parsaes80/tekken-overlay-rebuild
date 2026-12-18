package patterns
import "core:bytes"
import "core:fmt"
import "core:strings"

// "48 89 05 ?? ?? ?? ??" as bytes plus a mask; mask[i] == false means any byte matches (a ??).
Pattern :: struct {
	bytes: [dynamic]u8,
	mask:  [dynamic]bool,
}

compile :: proc(text: string) -> (pattern: Pattern, ok: bool) {
    patternResult:Pattern
    pairs := strings.fields(text)
    for pair in pairs{
        if pair=="??" {
            append(&patternResult.bytes, 0x00)
            append(&patternResult.mask, false)
            fmt.printf("?? ")
        }
        else{
            num1 :u8= pair[0] >= 'A' ? pair[0] - 'A' + 10 : pair[0] - '0'
            num2 :u8= pair[1] >= 'A' ? pair[1] - 'A' + 10 : pair[1] - '0'
            num := num1<<4 + num2
            fmt.printf("%02x ",num)
            append(&patternResult.bytes, num)
            append(&patternResult.mask, true)
        }
    }
    fmt.println("")
    fmt.println(text)
	return patternResult , true
}

find_all :: proc(image: []u8, pattern: Pattern) -> (hits: [dynamic]int) {
	anchor := -1 // the first fixed byte; index_byte jumps between its occurrences
	for fixed, i in pattern.mask {
		if fixed {
			anchor = i
			break
		}
	}
	last := len(image) - len(pattern.bytes)
	if anchor < 0 || last < 0 do return
	at := anchor
	for at <= last + anchor {
		found := bytes.index_byte(image[at:last + anchor + 1], pattern.bytes[anchor])
		if found < 0 do break
		start := at + found - anchor
		at += found + 1
		match := true
		for b, i in pattern.bytes {
			if pattern.mask[i] && image[start + i] != b {
				match = false
				break
			}
		}
		if match do append(&hits, start)
	}
	return
}

// Kinds B and C: the 4 bytes at match+offset are a distance from the end of those 4 bytes.
rip_target :: proc(image: []u8, match, offset: int) -> int {
	at := match + offset
	distance := i32(image[at]) | i32(image[at + 1]) << 8 | i32(image[at + 2]) << 16 | i32(image[at + 3]) << 24
	return at + 4 + int(distance)
}
