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
	; headers.inc: HSTS, CORS, Cache headers support
	;

globals
{
	hsts_enabled	dq	0	; bool: enable HSTS header
	hsts_maxage	dq	31536000	; default 1 year
	cors_enabled	dq	0	; bool: enable CORS
	cors_origin	dq	0	; string: allowed CORS origin (e.g., "*")
	cache_enabled	dq	0	; bool: enable cache headers
}

	; Apply HSTS header to response if enabled
	; rdi == mimelike response object
	; Returns response object in rax
falign
headers$apply_hsts:
	prolog	headers$apply_hsts
	cmp	qword [hsts_enabled], 0
	je	.skip
	mov	rbx, rdi
	mov	rsi, .hsts_header
	mov	rdx, .hsts_value
	call	mimelike$setheader
	mov	rax, rbx
	jmp	.done
.skip:
	mov	rax, rdi
.done:
	epilog
cleartext .hsts_header, 'Strict-Transport-Security'
cleartext .hsts_value, 'max-age=31536000; includeSubDomains; preload'

	; Apply CORS headers to response if enabled
	; rdi == mimelike response object, rsi == request origin header
	; Returns response object in rax
falign
headers$apply_cors:
	prolog	headers$apply_cors
	cmp	qword [cors_enabled], 0
	je	.skip_cors
	mov	rbx, rdi
	mov	r12, rsi
	; if cors_origin is "*", allow all
	mov	rdi, [cors_origin]
	mov	rsi, .wildcard
	call	string$equals
	test	eax, eax
	jz	.check_specific
	; allow all origins
	mov	rdi, rbx
	mov	rsi, .cors_allow_origin
	mov	rdx, .wildcard
	call	mimelike$setheader
	jmp	.set_cors_methods
.check_specific:
	; check if request origin matches configured origin
	mov	rdi, r12
	mov	rsi, [cors_origin]
	call	string$equals
	test	eax, eax
	jz	.skip_cors_specific
	mov	rdi, rbx
	mov	rsi, .cors_allow_origin
	mov	rdx, r12
	call	mimelike$setheader
.skip_cors_specific:
.set_cors_methods:
	; set allowed methods
	mov	rdi, rbx
	mov	rsi, .cors_allow_methods
	mov	rdx, .cors_methods_value
	call	mimelike$setheader
	; set allowed headers
	mov	rdi, rbx
	mov	rsi, .cors_allow_headers
	mov	rdx, .cors_headers_value
	call	mimelike$setheader
	; set max age
	mov	rdi, rbx
	mov	rsi, .cors_max_age
	mov	rdx, .cors_maxage_value
	call	mimelike$setheader
	mov	rax, rbx
	jmp	.done_cors
.skip_cors:
	mov	rax, rdi
.done_cors:
	epilog
cleartext .wildcard, '*'
cleartext .cors_allow_origin, 'Access-Control-Allow-Origin'
cleartext .cors_allow_methods, 'Access-Control-Allow-Methods'
cleartext .cors_methods_value, 'GET, POST, PUT, DELETE, OPTIONS'
cleartext .cors_allow_headers, 'Access-Control-Allow-Headers'
cleartext .cors_headers_value, 'Content-Type, Authorization, X-Requested-With'
cleartext .cors_max_age, 'Access-Control-Max-Age'
cleartext .cors_maxage_value, '86400'

	; Apply cache headers to response
	; rdi == mimelike response object, rsi == cache control value
	; Returns response object in rax
falign
headers$apply_cache:
	prolog	headers$apply_cache
	cmp	qword [cache_enabled], 0
	je	.skip_cache
	mov	rbx, rdi
	mov	r12, rsi
	; set cache-control header
	mov	rdi, rbx
	mov	rsi, .cache_control
	mov	rdx, r12
	call	mimelike$setheader
	; set etag (simple hash of content for demo)
	mov	rdi, rbx
	mov	rsi, .etag_header
	mov	rdx, .etag_demo
	call	mimelike$setheader
	; set last-modified (current time for demo)
	mov	rdi, rbx
	mov	rsi, .last_modified
	mov	rdx, .last_modified_value
	call	mimelike$setheader
	mov	rax, rbx
	jmp	.done_cache
.skip_cache:
	mov	rax, rdi
.done_cache:
	epilog
cleartext .cache_control, 'Cache-Control'
cleartext .etag_header, 'ETag'
cleartext .etag_demo, '"33a64df551425fcc55e4d42a148795d9f25f89d4"'
cleartext .last_modified, 'Last-Modified'
cleartext .last_modified_value, 'Wed, 05 Jan 2026 12:00:00 GMT'
