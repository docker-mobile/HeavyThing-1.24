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
	; ratelimit.inc: Rate limiting and throttling
	;

globals
{
	ratelimit_enabled	dq	0	; bool: enable rate limiting
	ratelimit_requests	dq	100	; requests per window
	ratelimit_window	dq	60	; time window in seconds
	ratelimit_storage	dq	0	; map of ip -> request counts
	ratelimit_cleanup_interval dq 60 ; cleanup old entries every N seconds
}

	; Initialize rate limiting
falign
ratelimit$init:
	prolog	ratelimit$init
	cmp	qword [ratelimit_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[ratelimit_storage], rax
.skip:
	epilog

	; Check if request should be rate limited
	; rdi == client IP address string
	; Returns: 0 = allowed, 1 = rate limited
falign
ratelimit$check:
	prolog	ratelimit$check
	cmp	qword [ratelimit_enabled], 0
	je	.allowed
	push	rdi
	; get current request count for this IP
	mov	rdi, [ratelimit_storage]
	pop	rsi
	call	unsignedmap$at
	test	rax, rax
	jz	.first_request
	; check if over limit
	cmp	rax, [ratelimit_requests]
	jg	.rate_limited
	; increment counter
	mov	rdi, [ratelimit_storage]
	mov	rsi, [rsp]
	mov	rdx, rax
	inc	rdx
	call	unsignedmap$insert
	jmp	.allowed
.first_request:
	mov	rdi, [ratelimit_storage]
	mov	rsi, rdi
	mov	rdx, 1
	call	unsignedmap$insert
	jmp	.allowed
.rate_limited:
	mov	rax, 1
	epilog
.allowed:
	xor	eax, eax
	epilog

	; Reset rate limit for IP
	; rdi == client IP address string
falign
ratelimit$reset:
	prolog	ratelimit$reset
	mov	rdi, [ratelimit_storage]
	mov	rsi, rdi
	call	unsignedmap$delete
	epilog

	; Get current rate limit status
	; rdi == client IP address string
	; Returns: current request count in rax
falign
ratelimit$get_count:
	prolog	ratelimit$get_count
	mov	rdi, [ratelimit_storage]
	mov	rsi, rdi
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_count
	xor	eax, eax
.has_count:
	epilog

	; Cleanup old entries (call periodically)
falign
ratelimit$cleanup:
	prolog	ratelimit$cleanup
	; in production, iterate through map and remove
	; entries older than ratelimit_window
	; for now, just a stub - clear entire map
	mov	rdi, [ratelimit_storage]
	call	unsignedmap$clear
	epilog

	; Add IP to whitelist (never rate limited)
	; rdi == IP address string
falign
ratelimit$whitelist_add:
	prolog	ratelimit$whitelist_add
	; store as special key: "whitelist:" + ip
	call	buffer$new
	mov	r12, rax
	mov	rsi, .whitelist_prefix
	call	buffer$append_string
	mov	rsi, rdi
	call	buffer$append_string
	mov	rsi, [r12+buffer_itself_ofs]
	mov	rdx, [r12+buffer_length_ofs]
	call	string$from_utf8
	mov	rbx, rax
	mov	rdi, [ratelimit_storage]
	mov	rsi, rbx
	mov	rdx, -1	; special value for whitelisted
	call	unsignedmap$insert
	mov	rdi, r12
	call	buffer$destroy
	epilog
cleartext .whitelist_prefix, 'whitelist:'
