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
	; content.inc: Content negotiation (JSON, XML, HTML)
	;

globals
{
	content_negotiation_enabled dq 0	; bool: enable content negotiation
	preferred_format	dq	0	; 0=JSON, 1=XML, 2=HTML
}

	; Parse Accept header and determine format
	; rdi == Accept header value
	; Returns: 0=JSON, 1=XML, 2=HTML, 3=plain text
falign
content$negotiate:
	prolog	content$negotiate
	push	rdi
	; check for application/json
	mov	rsi, .accept_json
	call	string$contains
	test	eax, eax
	jnz	.is_json
	pop	rdi
	push	rdi
	; check for application/xml
	mov	rsi, .accept_xml
	call	string$contains
	test	eax, eax
	jnz	.is_xml
	pop	rdi
	push	rdi
	; check for text/html
	mov	rsi, .accept_html
	call	string$contains
	test	eax, eax
	jnz	.is_html
	pop	rdi
	; default to JSON
	xor	eax, eax
	epilog
.is_json:
	add	rsp, 8
	xor	eax, eax
	epilog
.is_xml:
	add	rsp, 8
	mov	eax, 1
	epilog
.is_html:
	add	rsp, 8
	mov	eax, 2
	epilog
cleartext .accept_json, 'application/json'
cleartext .accept_xml, 'application/xml'
cleartext .accept_html, 'text/html'

	; Set content type header based on format
	; rdi == mimelike response, rsi == format (0=JSON, 1=XML, 2=HTML)
	; Returns: response in rax
falign
content$set_type:
	prolog	content$set_type
	push	rdi rsi
	mov	rbx, rdi	; response
	pop	rsi rdi	; format in rsi, response in rdi
	mov	r12, rsi	; save format
	mov	rsi, mimelike$contenttype
	; set content type based on format
	cmp	r12d, 0
	jne	.not_json
	mov	rdx, mimelike$applicationjson
	jmp	.set_type
.not_json:
	cmp	r12d, 1
	jne	.not_xml
	mov	rdx, .content_xml
	jmp	.set_type
.not_xml:
	cmp	r12d, 2
	jne	.not_html
	mov	rdx, .content_html
	jmp	.set_type
.not_html:
	mov	rdx, mimelike$textplain
.set_type:
	call	mimelike$setheader
	mov	rax, rdi
	epilog
cleartext .content_xml, 'application/xml'
cleartext .content_html, 'text/html'

	; Convert data to JSON format
	; rdi == input buffer/data
	; Returns: JSON string in rax
falign
content$to_json:
	prolog	content$to_json
	; simple JSON wrapping
	call	buffer$new
	mov	rbx, rax
	mov	rsi, .json_open
	call	buffer$append_string
	mov	rsi, rdi
	call	buffer$append_string
	mov	rsi, .json_close
	call	buffer$append_string
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	epilog
cleartext .json_open, '{'
cleartext .json_close, '}'

	; Convert data to XML format
	; rdi == tag name, rsi == data
	; Returns: XML string in rax
falign
content$to_xml:
	prolog	content$to_xml
	push	rdi rsi
	call	buffer$new
	mov	rbx, rax
	pop	rsi rdi
	mov	r12, rdi	; tag name
	mov	r13, rsi	; data
	; open tag
	mov	rdi, rbx
	mov	rsi, .xml_open_tag
	call	buffer$append_string
	mov	rsi, r12
	call	buffer$append_string
	mov	rsi, .xml_tag_close
	call	buffer$append_string
	; data
	mov	rsi, r13
	call	buffer$append_string
	; close tag
	mov	rsi, .xml_close_tag
	call	buffer$append_string
	mov	rsi, r12
	call	buffer$append_string
	mov	rsi, .xml_tag_close
	call	buffer$append_string
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	epilog
cleartext .xml_open_tag, '<'
cleartext .xml_tag_close, '>'
cleartext .xml_close_tag, '</'

	; Encode string for safe JSON/XML output
	; rdi == input string
	; Returns: encoded string in rax
falign
content$encode_safe:
	prolog	content$encode_safe
	mov	rsi, rdi
	call	validation$sanitize_string
	epilog
