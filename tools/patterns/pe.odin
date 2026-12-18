package patterns

import "base:intrinsics"
import "core:debug/pe"
import "core:os"

// The exe laid out the way Windows maps it into memory: byte i is at RVA i.
Image :: struct {
	bytes:     []u8,
	timestamp: u32,
	sections:  []pe.Section_Header32,
}

@(private = "file")
read :: proc(data: []u8, offset: int, $T: typeid) -> (value: T, ok: bool) {
	if offset < 0 || offset + size_of(T) > len(data) do return
	return intrinsics.unaligned_load((^T)(raw_data(data[offset:]))), true
}

load_image :: proc(path: string) -> (image: Image, ok: bool) {
	file, err := os.read_entire_file(path, context.allocator)
	if err != nil do return
	defer delete(file)

	pe_at := int(read(file, pe.PE_SIGNATURE_OFFSET_INDEX_POS, u32le) or_return)
	if (read(file, pe_at, u32le) or_return) != pe.PE_SIGNATURE do return
	header := read(file, pe_at + 4, pe.File_Header) or_return
	optional_at := pe_at + 4 + size_of(pe.File_Header)
	optional := read(file, optional_at, pe.Optional_Header64) or_return
	if optional.magic != .PE32_PLUS do return

	image.bytes = make([]u8, optional.size_of_image)
	copy(image.bytes, file[:min(int(optional.size_of_headers), len(file))])
	image.sections = make([]pe.Section_Header32, header.number_of_sections)
	sections_at := optional_at + int(header.size_of_optional_header)
	for &section, i in image.sections {
		section = read(file, sections_at + i * size_of(pe.Section_Header32), pe.Section_Header32) or_return
		from := int(section.pointer_to_raw_data)
		size := int(min(section.size_of_raw_data, section.virtual_size))
		if from + size > len(file) || int(section.virtual_address) + size > len(image.bytes) do return
		copy(image.bytes[section.virtual_address:], file[from:][:size])
	}
	image.timestamp = u32(header.time_date_stamp)
	return image, true
}

section_name :: proc(image: Image, rva: int) -> string {
	for &s in image.sections {
		if int(s.virtual_address) <= rva && rva < int(s.virtual_address + s.virtual_size) {
			n := 0
			for n < len(s.name) && s.name[n] != 0 do n += 1
			return string(s.name[:n])
		}
	}
	return "?"
}
