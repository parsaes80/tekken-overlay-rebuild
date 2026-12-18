package patterns

import "core:strconv"
import "core:strings"
import "core:text/scanner"
import "core:fmt"

// Finds every Static("name", "pattern"..., offset) and Function("name", "pattern"...) call in the C++ source.
parse_addresses :: proc(source: string) -> (entries: [dynamic]Entry, ok: bool) {
	s: scanner.Scanner
	scanner.init(&s, source)
    for tok:=scanner.scan(&s); tok!= scanner.EOF; tok = scanner.scan(&s){
        if tok == scanner.Ident{
            if tok_text := scanner.token_text(&s); (tok_text=="Function") || (tok_text == "Static"){
                entry:Entry
                entry.kind = strings.to_lower(tok_text)

                scanner.scan(&s) // '(' token

                name_tok := scanner.scan(&s) 
                if name_tok != scanner.String do continue 
                name_text := scanner.token_text(&s)
                entry.name = name_text[1:len(name_text)-1]

                scanner.scan(&s) // ',' token
                scanner.scan(&s) 
                pattern_text := scanner.token_text(&s)
                entry.pattern = pattern_text[1:len(pattern_text)-1]

                scanner.scan(&s)
                if scanner.token_text(&s)[0] == ')' {
                    append(&entries, entry)
                    continue
                }

                scanner.scan(&s)
                entry.offset = strconv.parse_int(scanner.token_text(&s)) or_return
                append(&entries, entry)
            } 
        }
    }
    for entry in entries{
        fmt.println(entry)
    }
    
	return entries, true
}
