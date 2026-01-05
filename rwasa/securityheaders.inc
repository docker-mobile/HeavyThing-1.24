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
	; securityheaders.inc: Comprehensive security headers
	;

globals
{
	security_headers_enabled	dq	0	; bool: enable security headers
	include_security_headers	dq	1	; enable all headers
	xss_protection_enabled		dq	1	; X-XSS-Protection
	clickjack_protection		dq	1	; X-Frame-Options
	type_sniffing_protection	dq	1	; X-Content-Type-Options
	referrer_policy_enabled		dq	1	; Referrer-Policy
	permissions_policy_enabled	dq	1	; Permissions-Policy
}

	; Apply all security headers to response
	; rdi == mimelike response object
	; Returns: response in rax
falign
securityheaders$apply_all:
	prolog	securityheaders$apply_all
	cmp	qword [security_headers_enabled], 0
	je	.skip_all
	push	rdi
	; XSS Protection
	call	securityheaders$apply_xss_protection
	; Clickjack Protection
	call	securityheaders$apply_clickjack_protection
	; Type Sniffing Protection
	call	securityheaders$apply_type_sniffing
	; Content Security Policy (basic)
	call	securityheaders$apply_csp
	; Referrer Policy
	call	securityheaders$apply_referrer_policy
	; Permissions Policy
	call	securityheaders$apply_permissions_policy
	pop	rax
	epilog
.skip_all:
	mov	rax, rdi
	epilog

	; X-XSS-Protection header
	; rdi == response object
	; Returns: response in rax
falign
securityheaders$apply_xss_protection:
	prolog	securityheaders$apply_xss_protection
	cmp	qword [xss_protection_enabled], 0
	je	.skip_xss
	mov	rbx, rdi
	mov	rsi, .xss_header
	mov	rdx, .xss_value
	call	mimelike$setheader
	mov	rax, rbx
	jmp	.done_xss
.skip_xss:
	mov	rax, rdi
.done_xss:
	epilog
cleartext .xss_header, 'X-XSS-Protection'
cleartext .xss_value, '1; mode=block'

	; X-Frame-Options header (clickjack protection)
	; rdi == response object
	; Returns: response in rax
falign
securityheaders$apply_clickjack_protection:
	prolog	securityheaders$apply_clickjack_protection
	cmp	qword [clickjack_protection], 0
	je	.skip_clickjack
	mov	rbx, rdi
	mov	rsi, .frame_header
	mov	rdx, .frame_deny
	call	mimelike$setheader
	mov	rax, rbx
	jmp	.done_clickjack
.skip_clickjack:
	mov	rax, rdi
.done_clickjack:
	epilog
cleartext .frame_header, 'X-Frame-Options'
cleartext .frame_deny, 'DENY'

	; X-Content-Type-Options header
	; rdi == response object
	; Returns: response in rax
falign
securityheaders$apply_type_sniffing:
	prolog	securityheaders$apply_type_sniffing
	cmp	qword [type_sniffing_protection], 0
	je	.skip_type
	mov	rbx, rdi
	mov	rsi, .type_header
	mov	rdx, .nosniff
	call	mimelike$setheader
	mov	rax, rbx
	jmp	.done_type
.skip_type:
	mov	rax, rdi
.done_type:
	epilog
cleartext .type_header, 'X-Content-Type-Options'
cleartext .nosniff, 'nosniff'

	; Content-Security-Policy header (basic)
	; rdi == response object
	; Returns: response in rax
falign
securityheaders$apply_csp:
	prolog	securityheaders$apply_csp
	mov	rbx, rdi
	mov	rsi, .csp_header
	mov	rdx, .csp_value
	call	mimelike$setheader
	mov	rax, rbx
	epilog
cleartext .csp_header, 'Content-Security-Policy'
cleartext .csp_value, "default-src 'self'; script-src 'self'; style-src 'self'"

	; Referrer-Policy header
	; rdi == response object
	; Returns: response in rax
falign
securityheaders$apply_referrer_policy:
	prolog	securityheaders$apply_referrer_policy
	cmp	qword [referrer_policy_enabled], 0
	je	.skip_referrer
	mov	rbx, rdi
	mov	rsi, .referrer_header
	mov	rdx, .referrer_strict
	call	mimelike$setheader
	mov	rax, rbx
	jmp	.done_referrer
.skip_referrer:
	mov	rax, rdi
.done_referrer:
	epilog
cleartext .referrer_header, 'Referrer-Policy'
cleartext .referrer_strict, 'strict-origin-when-cross-origin'

	; Permissions-Policy header (formerly Feature-Policy)
	; rdi == response object
	; Returns: response in rax
falign
securityheaders$apply_permissions_policy:
	prolog	securityheaders$apply_permissions_policy
	cmp	qword [permissions_policy_enabled], 0
	je	.skip_permissions
	mov	rbx, rdi
	mov	rsi, .permissions_header
	mov	rdx, .permissions_value
	call	mimelike$setheader
	mov	rax, rbx
	jmp	.done_permissions
.skip_permissions:
	mov	rax, rdi
.done_permissions:
	epilog
cleartext .permissions_header, 'Permissions-Policy'
cleartext .permissions_value, 'geolocation=(), microphone=(), camera=()'

	; Disable caching of sensitive data
	; rdi == response object
	; Returns: response in rax
falign
securityheaders$disable_cache:
	prolog	securityheaders$disable_cache
	mov	rbx, rdi
	mov	rsi, .cache_control
	mov	rdx, .no_cache_value
	call	mimelike$setheader
	mov	rsi, .pragma
	mov	rdx, .pragma_value
	call	mimelike$setheader
	mov	rsi, .expires
	mov	rdx, .expires_value
	call	mimelike$setheader
	mov	rax, rbx
	epilog
cleartext .cache_control, 'Cache-Control'
cleartext .no_cache_value, 'no-store, no-cache, must-revalidate, max-age=0'
cleartext .pragma, 'Pragma'
cleartext .pragma_value, 'no-cache'
cleartext .expires, 'Expires'
cleartext .expires_value, '0'

	; Server header masking
	; rdi == response object, rsi == fake server string
	; Returns: response in rax
falign
securityheaders$mask_server:
	prolog	securityheaders$mask_server
	mov	rbx, rdi
	mov	r12, rsi
	mov	rsi, .server_header
	mov	rdx, r12
	call	mimelike$setheader
	mov	rax, rbx
	epilog
cleartext .server_header, 'Server'
