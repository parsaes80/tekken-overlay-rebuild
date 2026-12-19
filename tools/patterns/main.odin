package patterns

import "core:fmt"
import "core:os"

Entry :: struct {
	name:    string,
	kind:    string, // "function": the match is the address; "static": decode the rip-relative operand at offset
	pattern: string,
	offset:  int,
}

main :: proc() {
	if len(os.args) != 3 || os.args[1] != "check" {
		fmt.eprintln("WRONG INPUTS IDIOT 🫵😂")
		os.exit(2)
	}
    list_path := #directory + "../../overlay/game/GameAddresses.cpp"   // absolute; works from any working directory
    list_data, err := os.read_entire_file(list_path, context.allocator)
	entries, parsed := parse_addresses(auto_cast list_data)
	if !parsed || len(entries) == 0 {
		fmt.eprintln("can't parse the patterns in GameAddresses.cpp :(")
		os.exit(2)
	}
	image, ok := load_image(os.args[2])
	if !ok {
		fmt.eprintln("not a 64-bit Windows exe 💀:", os.args[2])
		os.exit(2)
	}
	fmt.printfln("build %v, image size %#x", image.timestamp, len(image.bytes))
	os.exit(check(image, entries[:]))
}

check :: proc(image: Image, entries: []Entry) -> (failures: int) {
	for e in entries {
		pattern, ok := compile(e.pattern)
		if !ok {
			fmt.printfln("  BAD  %-50s pattern text", e.name)
			failures += 1
			continue
		}
		hits := find_all(image.bytes, pattern)
		if len(hits) != 1 {
			fmt.printfln("  FAIL %-50s %d hits", e.name, len(hits))
			failures += 1
			continue
		}
		match := hits[0]
		if e.kind == "static" {
			target := rip_target(image.bytes, match, e.offset)
			fmt.printfln("  ok   %-50s match %#x -> %#x (%s)", e.name, match, target, section_name(image, target))
		} else {
			fmt.printfln("  ok   %-50s match %#x (%s)", e.name, match, section_name(image, match))
		}
	}
	fmt.println(failures == 0 ? "ALL PATTERNS RESOLVE" : "SOME PATTERNS FAILED")
	return
}
