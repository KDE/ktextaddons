#include <stdbool.h>
#include <string.h>

#include "chunk.h"
#include "table.h"

static cmark_chunk next_line(cmark_chunk *content)
{
    cmark_chunk line = {content->data, 0};
    while (line.len < content->len && line.data[line.len] != '\n' && line.data[line.len] != '\r') {
        line.len++;
    }
    bufsize_t end = line.len;
    if (end < content->len && content->data[end] == '\r') {
        end++;
    }
    if (end < content->len && content->data[end] == '\n') {
        end++;
    }
    content->data += end;
    content->len -= end;
    cmark_chunk_trim(&line);
    return line;
}

static cmark_chunk skip_leading_pipe(cmark_chunk row)
{
    if (row.len > 0 && row.data[0] == '|') {
        row.data++;
        row.len--;
    }
    return row;
}

// Takes the next cell off 'row'. Returns false when there are no more cells.
static bool next_cell(cmark_chunk *row, cmark_chunk *cell)
{
    if (row->len == 0) {
        return false;
    }
    bufsize_t pos = 0;
    while (pos < row->len && row->data[pos] != '|') {
        pos += (row->data[pos] == '\\' && pos + 1 < row->len) ? 2 : 1;
    }
    cell->data = row->data;
    cell->len = pos;
    cmark_chunk_trim(cell);

    if (pos < row->len) {
        pos++; // the separator
    }
    row->data += pos;
    row->len -= pos;
    return true;
}

static int count_cells(cmark_chunk row)
{
    cmark_chunk cell;
    int count = 0;
    row = skip_leading_pipe(row);
    while (next_cell(&row, &cell)) {
        count++;
    }
    return count;
}

static bool has_pipe(cmark_chunk line)
{
    return line.len > 0 && memchr(line.data, '|', line.len) != NULL;
}

static bool parse_delimiter_cell(cmark_chunk cell, cmark_table_align *align)
{
    const bool left = cell.len > 0 && cell.data[0] == ':';
    const bool right = cell.len > 1 && cell.data[cell.len - 1] == ':';
    const bufsize_t end = cell.len - (right ? 1 : 0);
    bufsize_t pos = left ? 1 : 0;
    if (pos >= end) {
        return false;
    }
    for (; pos < end; pos++) {
        if (cell.data[pos] != '-') {
            return false;
        }
    }
    if (left && right) {
        *align = CMARK_TABLE_ALIGN_CENTER;
    } else if (left) {
        *align = CMARK_TABLE_ALIGN_LEFT;
    } else if (right) {
        *align = CMARK_TABLE_ALIGN_RIGHT;
    } else {
        *align = CMARK_TABLE_ALIGN_NONE;
    }
    return true;
}

// Returns the alignment of each column, or NULL if 'row' isn't a delimiter row.
static cmark_table_align *parse_delimiter_row(cmark_mem *mem, cmark_chunk row, int columns)
{
    cmark_table_align *aligns = (cmark_table_align *)mem->calloc(columns, sizeof(*aligns));
    cmark_chunk cell;
    row = skip_leading_pipe(row);
    for (int i = 0; next_cell(&row, &cell); i++) {
        if (!parse_delimiter_cell(cell, &aligns[i])) {
            mem->free(aligns);
            return NULL;
        }
    }
    return aligns;
}

static void set_position(cmark_node *node, const cmark_node *paragraph, int line)
{
    node->start_line = node->end_line = line;
    node->start_column = paragraph->start_column;
    node->end_column = paragraph->end_column;
}

static void set_cell_content(cmark_mem *mem, cmark_node *node, cmark_chunk cell)
{
    node->data = (unsigned char *)mem->calloc(cell.len + 1, 1);
    for (bufsize_t i = 0; i < cell.len; i++) {
        if (cell.data[i] == '\\' && i + 1 < cell.len) {
            // Only \| belongs to the table syntax, the inline parser handles the others.
            if (cell.data[i + 1] != '|') {
                node->data[node->len++] = cell.data[i];
            }
            i++;
        }
        node->data[node->len++] = cell.data[i];
    }
}

static void append_row(cmark_mem *mem, cmark_node *table, const cmark_node *paragraph, cmark_chunk line, int line_number, const cmark_table_align *aligns, int columns, bool header)
{
    cmark_node *row = cmark_node_new_with_mem(CMARK_NODE_TABLE_ROW, mem);
    set_position(row, paragraph, line_number);
    cmark_node_append_child(table, row);

    cmark_chunk cell;
    line = skip_leading_pipe(line);
    for (int i = 0; i < columns && next_cell(&line, &cell); i++) {
        cmark_node *node = cmark_node_new_with_mem(CMARK_NODE_TABLE_CELL, mem);
        set_position(node, paragraph, line_number);
        node->as.table_cell.align = aligns[i];
        node->as.table_cell.header = header;
        set_cell_content(mem, node, cell);
        cmark_node_append_child(row, node);
    }
}

// Returns the alignment of each column, or NULL if the two lines don't start a table.
static cmark_table_align *parse_table_start(cmark_mem *mem, cmark_chunk header, cmark_chunk delimiter, int *columns)
{
    if (!has_pipe(header) || !has_pipe(delimiter)) {
        return NULL;
    }
    *columns = count_cells(header);
    if (*columns == 0 || count_cells(delimiter) != *columns) {
        return NULL;
    }
    return parse_delimiter_row(mem, delimiter, *columns);
}

typedef struct {
    cmark_table_align *aligns;
    int columns;
    cmark_chunk header;
    int header_line; // relative to the start of the content
    bufsize_t text_len; // length of the text before the table
    cmark_chunk body;
} table_start;

// The caller has to free start->aligns if this returns true.
static bool find_table(cmark_mem *mem, unsigned char *data, bufsize_t len, table_start *start)
{
    memset(start, 0, sizeof(*start));
    start->body.data = data;
    start->body.len = len;
    start->header = next_line(&start->body);
    while (start->body.len > 0) {
        const bufsize_t delimiter_start = len - start->body.len;
        const cmark_chunk delimiter = next_line(&start->body);
        start->aligns = parse_table_start(mem, start->header, delimiter, &start->columns);
        if (start->aligns != NULL) {
            return true;
        }
        start->text_len = delimiter_start;
        start->header = delimiter;
        start->header_line++;
    }
    return false;
}

bool cmark_contains_table(cmark_mem *mem, const cmark_strbuf *content)
{
    table_start start;
    if (!find_table(mem, content->ptr, content->size, &start)) {
        return false;
    }
    mem->free(start.aligns);
    return true;
}

void cmark_extract_table_from_paragraph(cmark_mem *mem, cmark_node *paragraph)
{
    table_start start;
    if (!find_table(mem, paragraph->data, paragraph->len, &start)) {
        return;
    }

    int line_number = paragraph->start_line + start.header_line;
    cmark_node *table = cmark_node_new_with_mem(CMARK_NODE_TABLE, mem);
    set_position(table, paragraph, line_number);
    table->end_line = paragraph->end_line;
    cmark_node_insert_after(paragraph, table);

    append_row(mem, table, paragraph, start.header, line_number, start.aligns, start.columns, true);
    line_number += 2;
    while (start.body.len > 0) {
        const cmark_chunk line = next_line(&start.body);
        if (line.len > 0) {
            append_row(mem, table, paragraph, line, line_number, start.aligns, start.columns, false);
        }
        line_number++;
    }
    mem->free(start.aligns);

    if (start.text_len > 0) {
        paragraph->len = start.text_len;
        paragraph->data[start.text_len] = '\0';
        paragraph->end_line = table->start_line - 1;
    } else {
        mem->free(paragraph->data);
        paragraph->data = NULL;
        cmark_node_free(paragraph);
    }
}
