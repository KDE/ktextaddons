#ifndef CMARK_TABLE_H
#define CMARK_TABLE_H

#include "buffer.h"
#include "node.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Returns whether the paragraph text 'content' contains a GFM table.
bool cmark_contains_table(cmark_mem *mem, const cmark_strbuf *content);

// Moves the GFM table that 'paragraph' contains, if any, to a table node after it.
// Has to be called before parsing inlines. Frees 'paragraph' if no text remains in it.
void cmark_extract_table_from_paragraph(cmark_mem *mem, cmark_node *paragraph);

#ifdef __cplusplus
}
#endif

#endif
