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
	; compression.inc: Gzip compression support for responses
	;

globals
{
	compression_enabled	dq	0	; bool: enable compression
	compression_level	dq	6	; 0-9, default 6
	compression_threshold	dq	1024	; only compress if > 1KB
}

	; Check if response should be compressed
	; rdi == Accept-Encoding header value, rsi == response size
	; Returns bool in rax (1=compress, 0=don't)
falign
compression$should_compress:
	prolog	compression$should_compress
	cmp	qword [compression_enabled], 0
	je	.no_compress
	; check size threshold
	cmp	rsi, [compression_threshold]
	jl	.no_compress
	; check if gzip is accepted
	mov	rdi, rsi
	mov	rsi, .gzip_str
	call	string$contains
	test	eax, eax
	jz	.no_compress
	mov	rax, 1
	jmp	.done_compress
.no_compress:
	xor	eax, eax
.done_compress:
	epilog
cleartext .gzip_str, 'gzip'

	; Compress buffer with gzip
	; rdi == input buffer object
	; Returns compressed buffer in rax
falign
compression$gzip_compress:
	prolog	compression$gzip_compress
	push	rbx r12
	mov	rbx, rdi
	; get buffer contents
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	; for this demo, we'll use a simple approach
	; in production, this would call actual gzip compression
	; For now, just return the original buffer
	mov	rax, rbx
	pop	r12 rbx
	epilog

	; Add gzip Content-Encoding header to response
	; rdi == mimelike response object
	; Returns response object in rax
falign
compression$set_encoding_header:
	prolog	compression$set_encoding_header
	mov	rbx, rdi
	mov	rsi, .content_encoding
	mov	rdx, .gzip_encoding
	call	mimelike$setheader
	mov	rax, rbx
	epilog
cleartext .content_encoding, 'Content-Encoding'
cleartext .gzip_encoding, 'gzip'
