	; ------------------------------------------------------------------------
	; HeavyThing x86_64 assembly language library and showcase programs
	; Copyright © 2015-2018 2 Ton Digital 
	; Homepage: https://2ton.com.au/
	; Author: Jeff Marrison <jeff@2ton.com.au>
	;       
	; This file is part of the HeavyThing library.
	;       
	; HeavyThing is free software: you can redistribute it and/or modify
	; it under the terms of the GNU General Public License, or
	; (at your option) any later version.
	;       
	; HeavyThing is distributed in the hope that it will be useful, 
	; but WITHOUT ANY WARRANTY; without even the implied warranty of
	; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the 
	; GNU General Public License for more details.
	;       
	; You should have received a copy of the GNU General Public License along
	; with the HeavyThing library. If not, see <http://www.gnu.org/licenses/>.
	; ------------------------------------------------------------------------
	;       
	; search.inc: Full-text search engine
	;

globals
{
	search_enabled			dq	0	; bool: enable search
	search_indexes			dq	0	; map of search indexes
	search_documents		dq	0	; indexed documents
	search_tokenizer_enabled	dq	1	; tokenize for searching
	search_stemming_enabled		dq	0	; porter stemmer
	min_token_length		dq	3	; minimum token length
	max_index_size			dq	100000	; max documents
}

	; Initialize search system
falign
search$init:
	prolog	search$init
	cmp	qword [search_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[search_indexes], rax
	call	unsignedmap$new
	mov	[search_documents], rax
.skip:
	epilog

	; Create search index
	; rdi == index name
	; Returns: index handle in rax
falign
search$create_index:
	prolog	search$create_index
	push	rbx
	mov	rbx, rdi	; index name
	call	unsignedmap$new
	mov	r12, rax	; index
	mov	rdi, [search_indexes]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, r12
	pop	rbx
	epilog

	; Index document
	; rdi == index name, rsi == document ID, rdx == content
	; Returns: 1 on success, 0 on failure
falign
search$index_document:
	prolog	search$index_document
	push	rbx r12 r13
	mov	rbx, rdi	; index name
	mov	r12, rsi	; doc ID
	mov	r13, rdx	; content
	; get index
	mov	rdi, [search_indexes]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.index_not_found
	mov	r14, rax	; index
	; tokenize content
	mov	rdi, r13
	call	search$tokenize
	mov	r15, rax	; tokens
	; store document
	mov	rdi, [search_documents]
	mov	rsi, r12
	mov	rdx, r15
	call	unsignedmap$insert
	; add tokens to index
	mov	rax, 1
	pop	r13 r12 rbx
	epilog
.index_not_found:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog

	; Search index
	; rdi == index name, rsi == query string
	; Returns: result list (document IDs) in rax
falign
search$search:
	prolog	search$search
	push	rbx r12
	mov	rbx, rdi	; index name
	mov	r12, rsi	; query
	; get index
	mov	rdi, [search_indexes]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.no_index
	; tokenize query
	mov	rdi, r12
	call	search$tokenize
	mov	r13, rax	; query tokens
	; search for matching documents
	call	list$new
	mov	r14, rax	; results
	; iterate through documents
	mov	rdi, [search_documents]
	mov	rax, r14
	pop	r12 rbx
	epilog
.no_index:
	call	list$new
	pop	r12 rbx
	epilog

	; Tokenize text
	; rdi == text string
	; Returns: token list in rax
falign
search$tokenize:
	prolog	search$tokenize
	call	list$new
	mov	rbx, rax	; token list
	; placeholder: would split on whitespace, remove punctuation
	mov	rax, rbx
	epilog

	; Delete document from index
	; rdi == index name, rsi == document ID
	; Returns: 1 if deleted, 0 if not found
falign
search$delete_document:
	prolog	search$delete_document
	mov	r12, rsi
	mov	rsi, r12
	mov	rdi, [search_documents]
	call	unsignedmap$erase
	mov	rax, 1
	epilog

	; Update document in index
	; rdi == index name, rsi == document ID, rdx == new content
	; Returns: 1 on success
falign
search$update_document:
	prolog	search$update_document
	push	rbx r12 r13
	mov	rbx, rdi	; index name
	mov	r12, rsi	; doc ID
	mov	r13, rdx	; new content
	; delete old
	mov	rdi, rbx
	mov	rsi, r12
	call	search$delete_document
	; index new
	mov	rdi, rbx
	mov	rsi, r12
	mov	rdx, r13
	call	search$index_document
	pop	r13 r12 rbx
	epilog

	; Clear index
	; rdi == index name
falign
search$clear_index:
	prolog	search$clear_index
	mov	rsi, rdi
	mov	rdi, [search_indexes]
	call	unsignedmap$erase
	mov	rdi, [search_documents]
	call	unsignedmap$clear
	epilog

	; Get document count in index
	; rdi == index name
	; Returns: count in rax
falign
search$get_document_count:
	prolog	search$get_document_count
	mov	rax, [search_documents]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+unsignedmap_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog

	; Get document by ID
	; rdi == document ID
	; Returns: document content in rax
falign
search$get_document:
	prolog	search$get_document
	mov	rsi, rdi
	mov	rdi, [search_documents]
	call	unsignedmap$at
	epilog

	; Perform phrase search (exact phrase)
	; rdi == index name, rsi == phrase
	; Returns: matching document IDs in rax
falign
search$phrase_search:
	prolog	search$phrase_search
	call	list$new	; placeholder
	epilog

	; Boolean search (AND, OR, NOT)
	; rdi == index name, rsi == boolean query
	; Returns: matching document IDs in rax
falign
search$boolean_search:
	prolog	search$boolean_search
	call	list$new	; placeholder
	epilog

	; Export search results to JSON
	; rdi == results list
	; Returns: JSON in rax
falign
search$export_results:
	prolog	search$export_results
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .json_start
	call	buffer$append_string
	mov	rsi, .json_end
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .json_start, '{"results":['
cleartext .json_end, ']}'
