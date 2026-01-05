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
	; validation.inc: Request validation and sanitization
	;

globals
{
	validation_enabled	dq	0	; bool: enable validation
	max_request_size	dq	1048576	; 1MB default
	max_header_size		dq	8192	; 8KB default
	dangerous_patterns	dq	0	; list of regex patterns to block
}

	; Validate request size
	; rdi == request size in bytes
	; Returns: 0 = fail, non-zero = pass
falign
validation$check_request_size:
	prolog	validation$check_request_size
	cmp	rdi, [max_request_size]
	jg	.size_fail
	mov	rax, 1
	jmp	.done_size
.size_fail:
	xor	eax, eax
.done_size:
	epilog

	; Validate header size
	; rdi == header size in bytes
	; Returns: 0 = fail, non-zero = pass
falign
validation$check_header_size:
	prolog	validation$check_header_size
	cmp	rdi, [max_header_size]
	jg	.hdr_fail
	mov	rax, 1
	jmp	.done_hdr
.hdr_fail:
	xor	eax, eax
.done_hdr:
	epilog

	; Sanitize user input string
	; rdi == input string
	; Returns: sanitized string in rax
falign
validation$sanitize_string:
	prolog	validation$sanitize_string
	push	rbx r12
	mov	r12, rdi
	call	buffer$new
	mov	rbx, rax
	mov	rdi, r12
	xor	esi, esi
	; iterate through string
.loop:
	call	string$charat
	test	eax, eax
	jz	.done_sanitize
	; check for dangerous characters
	cmp	eax, '<'
	je	.escape_lt
	cmp	eax, '>'
	je	.escape_gt
	cmp	eax, '"'
	je	.escape_quote
	cmp	eax, 0x27	; '
	je	.escape_apos
	cmp	eax, '&'
	je	.escape_amp
	jmp	.add_char
.escape_lt:
	mov	rdi, rbx
	mov	rsi, .escaped_lt
	call	buffer$append_string
	jmp	.next_char
.escape_gt:
	mov	rdi, rbx
	mov	rsi, .escaped_gt
	call	buffer$append_string
	jmp	.next_char
.escape_quote:
	mov	rdi, rbx
	mov	rsi, .escaped_quote
	call	buffer$append_string
	jmp	.next_char
.escape_apos:
	mov	rdi, rbx
	mov	rsi, .escaped_apos
	call	buffer$append_string
	jmp	.next_char
.escape_amp:
	mov	rdi, rbx
	mov	rsi, .escaped_amp
	call	buffer$append_string
	jmp	.next_char
.add_char:
	mov	rdi, rbx
	mov	rsi, rax
	call	buffer$append_byte
.next_char:
	add	rsi, 1
	jmp	.loop
.done_sanitize:
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	pop	r12 rbx
	epilog
cleartext .escaped_lt, '&lt;'
cleartext .escaped_gt, '&gt;'
cleartext .escaped_quote, '&quot;'
cleartext .escaped_apos, '&#39;'
cleartext .escaped_amp, '&amp;'

	; Validate email format
	; rdi == email string
	; Returns: 0 = invalid, 1 = valid
falign
validation$is_valid_email:
	prolog	validation$is_valid_email
	push	rdi
	; simple check: must contain @ and .
	mov	rsi, .at_sign
	call	string$contains
	test	eax, eax
	jz	.invalid_email
	pop	rdi
	mov	rsi, .dot_sign
	call	string$contains
	test	eax, eax
	jz	.invalid_email
	mov	rax, 1
	jmp	.done_email
.invalid_email:
	xor	eax, eax
.done_email:
	epilog
cleartext .at_sign, '@'
cleartext .dot_sign, '.'

	; Validate URL path (no directory traversal)
	; rdi == path string
	; Returns: 0 = unsafe, 1 = safe
falign
validation$is_safe_path:
	prolog	validation$is_safe_path
	; check for ../ pattern
	mov	rsi, .parent_dir
	call	string$contains
	test	eax, eax
	jnz	.unsafe_path
	mov	rax, 1
	jmp	.done_path
.unsafe_path:
	xor	eax, eax
.done_path:
	epilog
cleartext .parent_dir, '../'

	; Check if string contains SQL injection patterns
	; rdi == input string
	; Returns: 0 = safe, 1 = suspicious
falign
validation$has_sql_injection:
	prolog	validation$has_sql_injection
	push	rdi
	mov	rsi, .sql_drop
	call	string$contains
	test	eax, eax
	jnz	.sql_detected
	pop	rdi
	mov	rsi, .sql_delete
	call	string$contains
	test	eax, eax
	jnz	.sql_detected
	pop	rdi
	mov	rsi, .sql_insert
	call	string$contains
	test	eax, eax
	jnz	.sql_detected
	xor	eax, eax
	jmp	.done_sql
.sql_detected:
	mov	rax, 1
.done_sql:
	epilog
cleartext .sql_drop, 'DROP'
cleartext .sql_delete, 'DELETE'
cleartext .sql_insert, 'INSERT'
