/* HEADER FILE GENERATOR -- version 0.4 -- public domain or MIT. No warranty.
   Use at your own risk.

   LIMITATIONS:
   1 - Does not actually make sure that your function definitions are well
   formed. It assumes that you have written your functions using the correct
   syntax.

   2 - It only generates function definitions and nothing else. So, you will
   likely need to have another header that includes the generated header and
   that header has everything else your program needs (enums, structs, unions,
   preprocessor directives, etc...)

   For example:

   In file.h:
   #ifndef FILE_H
   #define FILE_H

   #include "file_generated.h"
   ...
   ...
   #endif FILE_H

   In file.c:
   #include "file.h"

   API:

   // file_count: number of files that you want headers generated for.
   // file_names: paths of files that you want headers generated for.
   // generated_file_postfix: string to be appended to the name of each generated file.
   void generate_headers(int file_count, string8 *file_names, string8 generated_file_postfix);

   The name of the generated file is the name of the original file, with the .c extension removed, and generated_file_postfix appended.

   For example:
   let generated_file_postfix = "_gen.h"
   file.c -> file_gen.h

   If you pass in an empty string for generated_file_postfix, the postfix will default to "_generated.h"
   file.c -> file_generated.h

   Usage example:

    int main(void) {
        string_ctx_init(&ctx);

        string8 file_names[] = {s("hg.c")};
        generate_headers(array_count(file_names), file_names, s(""));
        return 0;
    }
*/

#include <stdio.h>
#include <limits.h>

#define DS_IMPLEMENTATION
#include "ds.h"
#undef DS_IMPLEMENTATION

#ifdef OS_WINDOWS
#include <windows.h>  // file I/O functions.
#elif OS_LINUX
#include <errno.h>    // errno, EINTR
#include <fcntl.h>    // open, O_*
#include <sys/stat.h> // fstat, struct stat, S_ISREG
#include <unistd.h>   // read, write, close, ssize_t
#endif

#define MAX_CHUNKS 16364
#define STRING_CHUNK_LEN 48

#define STR_ARG(x) (int)(x).length, (x).data
#define STR_FMT "%.*s"


#ifdef __cplusplus
extern "C" {
#endif

void generate_headers(string8 *file_paths, u64 file_path_count, string8 generated_file_postfix);
#ifdef __cplusplus
}
#endif

// the single-character tokens' enum value
// is just the ascii value for that character
// so, we don't have to enumerate them here.
// but we enumerate them anyway just to silence warnings.
typedef enum token_kind {
    TOKEN_KIND_LPAREN = '(',
    TOKEN_KIND_SEMICOLON = ';',
    TOKEN_KIND_LBRACE = '{',
    TOKEN_KIND_IDENT = 256,
} token_kind;

typedef struct token token;
struct token {
    token_kind kind;
    u8 *at;
};

typedef struct tokenizer tokenizer;
struct tokenizer {
    u8 *at;
    u8 *end;
    token *tokens;
    u64 token_count;
    u64 current_token;
};

typedef struct string_chunk string_chunk;
struct string_chunk {
    string_chunk *next;
    string_chunk *prev;
    u8 len;
    u8 data[STRING_CHUNK_LEN];
};

typedef struct string_chunk_list string_chunk_list;
struct string_chunk_list {
    string_chunk *first;
    string_chunk *last;
    u64 chunk_count;
    u64 total_size; // total bytes across all chunks
};

typedef struct string_chunk_ctx string_chunk_ctx;
struct string_chunk_ctx {
    string_chunk chunks[MAX_CHUNKS];
    i32 first_free;
    i32 next_free[MAX_CHUNKS];
};

global string_chunk_ctx ctx;

internal b32 is_upper(u8 ch) {
    return (ch >= 'A') && (ch <= 'Z');
}

internal b32 is_lower(u8 ch) {
    return (ch >= 'a') && (ch <= 'z');
}

internal b32 is_alpha(u8 ch) {
    return is_upper(ch) || is_lower(ch);
}

internal b32 is_whitespace(u8 c) {
    return c == ' '  ||
           c == '\t' ||
           c == '\n' ||
           c == '\r' ||
           c == '\f' ||
           c == '\v';
}

internal b32 starts_ident(u8 ch) {
    return is_alpha(ch) || ch == '_';
}

internal b32 is_num(u8 ch) {
    return ch >= '0' && ch <= '9';
}

internal b32 is_alphanumeric(u8 ch) {
    return is_alpha(ch) || is_num(ch);
}

internal b32 continues_ident(u8 ch) {
    return is_alphanumeric(ch) || ch == '_';
}

internal u8 peek_char(tokenizer *t) {
    return *t->at;
}

internal u8 eat_char(tokenizer *t) {
    u8 orig = *t->at;
    t->at++;
    return orig;
}

internal token peek_token(tokenizer *t) {
    return t->tokens[t->current_token];
}

internal token eat_token(tokenizer *t) {
    token orig = t->tokens[t->current_token];
    t->current_token++;
    return orig;
}

internal void make_token(tokenizer *t, token_kind kind, u8 *at) {
    t->tokens[t->token_count] = (token){.kind = kind, .at = at};
    t->token_count++;
}

internal string8 token_string(token tok) {
    u8 *p = tok.at;
    while(continues_ident(*p)) p++;
    return (string8){tok.at, (u64)(p - tok.at)};
}

#if defined(OS_WINDOWS)
internal string8 read_entire_file(mem_arena *arena, string8 file_path) {
    string8 out = {0, 0};
    HANDLE file = CreateFileA(str_to_cstr(arena, file_path),
                  GENERIC_READ,
                  FILE_SHARE_READ,
                  NULL,
                  OPEN_EXISTING,
                  FILE_ATTRIBUTE_NORMAL,
                  0);
    if(file == INVALID_HANDLE_VALUE) {
        return out;
    }

    LARGE_INTEGER file_size = {0};
    if(!GetFileSizeEx(file, &file_size)) {
        CloseHandle(file);
        return out;
    }

    u64 size = (u64)file_size.QuadPart;
    u8 *buffer = arena_push_array(arena, u8, size + 1);

    u64 done = 0;
    while(done < size) {
        u64 remaining = size - done;
        DWORD to_read = min(UINT_MAX, remaining);
        DWORD bytes_read = 0;
        if(!ReadFile(file, buffer + done, to_read, &bytes_read, NULL) || bytes_read == 0) {
            break;
        }
        done += bytes_read;
    }
    CloseHandle(file);
    buffer[done] = '\0';
    return (string8){.data = buffer, .length = done};
}

internal void write_entire_file(mem_arena *arena, string8 file_path, string8 f) {
    HANDLE file = CreateFileA(str_to_cstr(arena, file_path),
                  GENERIC_WRITE,
                  0,
                  NULL,
                  CREATE_ALWAYS,
                  FILE_ATTRIBUTE_NORMAL,
                  0);
    if(file == INVALID_HANDLE_VALUE) {
        return;
    }

    u64 done = 0;
    while(done < f.length) {
        u64 remaining = f.length - done;
        DWORD to_write = min(UINT_MAX, remaining);
        DWORD written = 0;
        if(!WriteFile(file, f.data + done, to_write, &written, NULL) || written == 0) {
            break;
        }
        done += written;
    }
    CloseHandle(file);
}
#elif defined(OS_LINUX)

#define IO_CHUNK_MAX 0x7ffff000ULL

internal string8 read_entire_file(mem_arena *arena, string8 file_path) {
    string8 out = {0, 0};
    int fd = open(str_to_cstr(arena, file_path), O_RDONLY);
    if(fd < 0) {
        return out;
    }

    struct stat st;
    if(fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
        close(fd);
        return out;
    }

    u64 size = (u64)st.st_size;
    u8 *buffer = arena_push_array(arena, u8, size + 1);

    u64 done = 0;
    while(done < size) {
        u64 remaining = size - done;
        size_t to_read = min(IO_CHUNK_MAX, remaining);
        ssize_t bytes_read = read(fd, buffer + done, to_read);
        if(bytes_read < 0) {
            if(errno == EINTR) continue;
            break;
        }
        if(bytes_read == 0) {
            break;
        }
        done += (u64)bytes_read;
    }
    close(fd);
    buffer[done] = '\0';
    return (string8){.data = buffer, .length = done};
}

internal void write_entire_file(mem_arena *arena, string8 file_path, string8 f) {
    int fd = open(str_to_cstr(arena, file_path), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd < 0) {
        return;
    }

    u64 done = 0;
    while(done < f.length) {
        u64 remaining = f.length - done;
        size_t to_write = min(IO_CHUNK_MAX, remaining);
        ssize_t written = write(fd, f.data + done, to_write);
        if(written < 0) {
            if(errno == EINTR) continue;
            break;
        }
        if(written == 0) {
            break;
        }
        done += (u64)written;
    }
    close(fd);
}
#elif defined(OS_MAC)
#endif

internal void eat_all_whitespaces(tokenizer *t) {
    while(is_whitespace(*t->at)) {
        eat_char(t);
    }
}

internal b32 tokenizer_is_at_end(tokenizer *t) {
    if(!(*t->at)) {
        return true;
    }
    return false;
}

// relies on the buffer being null terminated.
internal tokenizer tokenize(mem_arena *arena, string8 file) {
    tokenizer t;
    t.at = file.data;
    t.end = file.data + file.length;
    t.tokens = arena_push_array(arena, token, file.length + 2);
    t.token_count = 0;
    t.current_token = 0;

    while(1) {
        eat_all_whitespaces(&t);

        u8 ch = eat_char(&t);
        switch(ch) {
            case '\0': make_token(&t, '\0', t.at - 1); return t;
            case '(': make_token(&t, '(', t.at - 1); break;
            case ')': make_token(&t, ')', t.at - 1); break;
            case '{': make_token(&t, '{', t.at - 1); break;
            case '}': make_token(&t, '}', t.at - 1); break;
            case ';': make_token(&t, ';', t.at - 1); break;
            case '*': make_token(&t, '*', t.at - 1); break;
            case ',': make_token(&t, ',', t.at - 1); break;
            case '#': {
                // skip whole preprocessor directive, honoring line continuations
                while(!tokenizer_is_at_end(&t) && *t.at != '\n') {
                    if(*t.at == '\\') {
                        eat_char(&t);
                        if(*t.at == '\r') eat_char(&t);
                        if(*t.at == '\n') eat_char(&t);
                    } else {
                        eat_char(&t);
                    }
                }
            } break;
            case '"':
            case '\'': {
                u8 quote = ch;
                while(!tokenizer_is_at_end(&t) && *t.at != quote) {
                    if(*t.at == '\\' && t.at[1]) {
                        eat_char(&t);
                    }
                    eat_char(&t);
                }
                if(!tokenizer_is_at_end(&t)) {
                    eat_char(&t);
                }
            } break;
            case '/': {
                if(peek_char(&t) == '*') {
                    eat_char(&t);
                    while(!tokenizer_is_at_end(&t) && !(t.at[0] == '*' && t.at[1] == '/')) {
                        eat_char(&t);
                    }
                    if(!tokenizer_is_at_end(&t)) {
                        eat_char(&t);
                        eat_char(&t);
                    }
                } else if(peek_char(&t) == '/') {
                    while(!tokenizer_is_at_end(&t) && *t.at != '\n') {
                        eat_char(&t);
                    }
                }
            } break;
            default: {
                if(starts_ident(ch)) {
                    make_token(&t, TOKEN_KIND_IDENT, t.at - 1);
                    while(continues_ident(peek_char(&t))) {
                        eat_char(&t);
                    }
                } else if(is_num(ch)) {
                    while(continues_ident(peek_char(&t)) || peek_char(&t) == '.') {
                        eat_char(&t);
                    }
                }
            } break;
        }
    }
}

internal b32 eat_balanced(tokenizer *t, u8 open, u8 close, token *closer) {
    i32 depth = 0;
    while(peek_token(t).kind != '\0') {
        token tok = eat_token(t);
        if(tok.kind == open) {
            depth++;
        } else if(tok.kind == close) {
            depth--;
            if(depth == 0) {
                *closer = tok;
                return true;
            }
        }
    }
    return false;
}

internal b32 is_a_c_file(string8 file_name) {
    if(file_name.length < 3 ||
       file_name.data[file_name.length - 2] != '.' ||
       file_name.data[file_name.length - 1] != 'c') {
        return false;
    }
    return true;
}

internal void string_ctx_init(string_chunk_ctx *ctx) {
    memory_set(ctx, 0, sizeof(*ctx));

    ctx->first_free = 0;
    for (i32 i = 0; i < MAX_CHUNKS - 1; i++) {
        ctx->next_free[i] = i + 1;
    }
    ctx->next_free[MAX_CHUNKS - 1] = -1;
}

// slot 0 is reserved as "null". returns NULL when the pool is exhausted.
internal string_chunk *get_free_chunk(string_chunk_ctx *ctx) {
    i32 slot = ctx->first_free;
    if(slot == -1) {
        return NULL;
    }
    ctx->first_free = ctx->next_free[slot];
    ctx->next_free[slot] = 0;
    string_chunk *result = &ctx->chunks[slot];
    result->next = 0;
    result->prev = 0;
    result->len = 0;
    return result;
}

internal string8 str_from_chunks(mem_arena *arena, string_chunk_list *list) {
    if(!list->total_size) {
        return (string8){0, 0};
    }
    u8 *data = arena_push_array(arena, u8, list->total_size);
    u64 offset = 0;
    for(string_chunk *chunk = list->first; chunk; chunk = chunk->next) {
        memory_copy(data + offset, chunk->data, chunk->len);
        offset += chunk->len;
    }
    return (string8){data, list->total_size};
}

internal void string_builder_append(string_chunk_list *list, string8 string) {
    u64 remaining = string.length;
    while(remaining) {
        string_chunk *chunk = list->last;
        if(!chunk || chunk->len == STRING_CHUNK_LEN) {
            string_chunk *new_chunk = get_free_chunk(&ctx);
            if(!new_chunk) {
                printf("string chunk pool exhausted\n");
                return;
            }
            new_chunk->prev = chunk;
            if(chunk) {
                chunk->next = new_chunk;
            } else {
                list->first = new_chunk;
            }
            list->last = new_chunk;
            list->chunk_count++;
            chunk = new_chunk;
        }

        u64 space_left_in_chunk = STRING_CHUNK_LEN - chunk->len;
        u64 bytes_to_copy = min(remaining, space_left_in_chunk);
        memory_copy(chunk->data + chunk->len, string.data, bytes_to_copy);
        chunk->len += bytes_to_copy;
        list->total_size += bytes_to_copy;
        string.data += bytes_to_copy;
        remaining -= bytes_to_copy;
    }
}

internal void delete_chunk(string_chunk_ctx *ctx, string_chunk_list *list, string_chunk *chunk) {
    string_chunk *prev = chunk->prev;
    string_chunk *next = chunk->next;

    if(prev) {
        prev->next = next;
    } else {
        list->first = next;
    }

    if(next) {
        next->prev = prev;
    } else {
        list->last = prev;
    }
    list->chunk_count--;

    memory_set(chunk, 0, sizeof(string_chunk));
    i32 slot = chunk - ctx->chunks;
    ctx->next_free[slot] = ctx->first_free;
    ctx->first_free = slot;
}

internal void string_builder_reset(string_chunk_list *list) {
    while(list->first) {
        delete_chunk(&ctx, list, list->first);
    }
    memory_zero_struct(list);
}

internal void string_builder_chop_from_right(string_chunk_list *list, u64 bytes_to_chop) {
    while(bytes_to_chop && list->last) {
        string_chunk *tail = list->last;
        u64 bytes_chopped = min(tail->len, bytes_to_chop);
        tail->len -= bytes_chopped;
        list->total_size -= bytes_chopped;
        bytes_to_chop -= bytes_chopped;
        if(tail->len == 0) {
            delete_chunk(&ctx, list, tail);
        }
    }
}

internal void string_builder_chop_from_left(string_chunk_list *list, u64 bytes_to_chop) {
    while(bytes_to_chop && list->first) {
        string_chunk *first = list->first;
        u64 bytes_chopped = min(first->len, bytes_to_chop);
        list->total_size -= bytes_chopped;
        bytes_to_chop -= bytes_chopped;
        if(bytes_chopped == first->len) {
            delete_chunk(&ctx, list, first);
        } else {
            // compact: shift remaining bytes down to index 0
            u64 remaining = first->len - bytes_chopped;
            for(u64 i = 0; i < remaining; i++) {
                first->data[i] = first->data[i + bytes_chopped];
            }
            first->len = remaining;
        }
    }
}

internal u8 string_builder_last_character(string_chunk_list *list) {
    string_chunk *last = list->last;
    return last->data[last->len - 1];
}

internal u8 string_builder_first_character(string_chunk_list *list) {
    return list->first->data[0];
}

internal void string_builder_trim_from_right(string_chunk_list *list) {
    while(list->last && is_whitespace(string_builder_last_character(list))) {
        string_builder_chop_from_right(list, 1);
    }
}

internal void string_builder_trim_from_left(string_chunk_list *list) {
    while(list->first && is_whitespace(string_builder_first_character(list))) {
        string_builder_chop_from_left(list, 1);
    }
}

internal void string_builder_trim_from_both_sides(string_chunk_list *list) {
    string_builder_trim_from_left(list);
    string_builder_trim_from_right(list);
}

internal void string_builder_uppercase(string_chunk_list *list) {
    for(string_chunk *chunk = list->first; chunk; chunk = chunk->next) {
        for(int i = 0; i < chunk->len; i++) {
            if(is_alpha(chunk->data[i])) {
                chunk->data[i] &= ~0x20;
            }
        }
    }
}

internal string8 file_name_from_path(string8 file_path) {
    for(u64 k = file_path.length; k > 0; k--) {
        u8 c = file_path.data[k - 1];
        if(c == '/' || c == '\\') {
            return (string8){file_path.data + k, file_path.length - k};
        }
    }
    return file_path;
}

internal void parse_tokens_and_generate(mem_arena *arena, string8 file_path, string8 generated_file_postfix, tokenizer *t) {
    string8 file_name = file_name_from_path(file_path);

    string_chunk_list path_builder = {0};
    string_builder_append(&path_builder, file_name);
    string_builder_uppercase(&path_builder);
    string8 include_guard_path = str_from_chunks(arena, &path_builder);
    for(u64 k = 0; k < include_guard_path.length; k++) {
        if(!is_alphanumeric(include_guard_path.data[k])) {
            include_guard_path.data[k] = '_';
        }
    }
    if(include_guard_path.length >= 2) {
        include_guard_path.data[include_guard_path.length - 1] = 'H';
        include_guard_path.data[include_guard_path.length - 2] = '_';
    }

    string_chunk_list file_builder = {0};
    string_builder_append(&file_builder, s("#ifndef "));
    string_builder_append(&file_builder, include_guard_path);
    string_builder_append(&file_builder, s("\n"));
    string_builder_append(&file_builder, s("#define "));
    string_builder_append(&file_builder, include_guard_path);
    string_builder_append(&file_builder, s("\n\n"));

    token decl_start = {0};   // first token of the current declaration
    b32   in_decl = false;    // is decl_start valid?
    token previously_consumed_token = {0};

    // eat_balanced leaves us on the '\0' token when it fails,
    // so an unmatched bracket ends the loop naturally.
    while(peek_token(t).kind != '\0') {
        token tok = peek_token(t);

        if(!in_decl) {
            decl_start = tok;
            in_decl = true;
        }

        switch(tok.kind) {
            case '(': {
                token before = previously_consumed_token;
                token close_paren;
                if(!eat_balanced(t, '(', ')', &close_paren)) {
                    break;
                }
                previously_consumed_token = close_paren;

                b32 is_def = (peek_token(t).kind == '{') &&
                             (decl_start.at != tok.at) &&
                             (before.kind == TOKEN_KIND_IDENT);
                if(!is_def) {
                    break;
                }

                // everything except main() is emitted, including static/internal.
                b32 should_skip_generating_this_function = str_match(token_string(before), s("main"));
                if(!should_skip_generating_this_function) {
                    string8 function_signature = {decl_start.at, (u64)(close_paren.at - decl_start.at + 1)};
                    string_builder_append(&file_builder, function_signature);
                    string_builder_append(&file_builder, s(";\n"));
                }

                token body_end;
                if(!eat_balanced(t, '{', '}', &body_end)) {
                    break;
                }
                previously_consumed_token = body_end;
                in_decl = false;
            } break;

            case '{': {
                // struct/enum/union body or initializer; declaration continues until ';'
                token close_brace;
                if(eat_balanced(t, '{', '}', &close_brace)) {
                    previously_consumed_token = close_brace;
                }
            } break;

            case ';': {
                eat_token(t);
                in_decl = false;
            } break;

            default: {
                previously_consumed_token = eat_token(t);
            } break;
        }
    }

    string_builder_append(&file_builder, s("\n#endif //"));
    string_builder_append(&file_builder, include_guard_path);
    string_builder_append(&file_builder, s("\n"));

    string8 file = str_from_chunks(arena, &file_builder);

    string_builder_reset(&path_builder);

    string_builder_append(&path_builder, file_path);
    string_builder_chop_from_right(&path_builder, 2); // chop off the ".h"
    if(!generated_file_postfix.length) {
        string_builder_append(&path_builder, s("_generated.h")); // append _generated.h
    } else {
        string_builder_append(&path_builder, generated_file_postfix);
    }
    string8 out_path = str_from_chunks(arena, &path_builder);

    write_entire_file(arena, out_path, file);

    string_builder_reset(&path_builder);
    string_builder_reset(&file_builder);
}

void generate_headers(string8 *file_paths, u64 file_path_count, string8 generated_file_postfix) {
    mem_arena *file_arena = arena_init(gibibytes(1));

    for(u64 i = 0; i < file_path_count; i++) {
        string8 file_path = file_paths[i];
        if(!is_a_c_file(file_path)) {
          printf("skipping (not a .c file): "STR_FMT"\n", STR_ARG(file_path));
          continue;
        }
        string8 file = read_entire_file(file_arena, file_path);
        if(!file.length) {
            printf("failed to read: "STR_FMT"\n", STR_ARG(file_path));
            arena_clear(file_arena);
            continue;
        }

        tokenizer t = tokenize(file_arena, file);

        parse_tokens_and_generate(file_arena, file_path, generated_file_postfix, &t);
        arena_clear(file_arena);
    }
    arena_destroy(file_arena);
}

int main(void) {
    string_ctx_init(&ctx);

    string8 file_paths[] = {s("hg.c")};
    generate_headers(file_paths, array_count(file_paths), s(""));
    return 0;
}
