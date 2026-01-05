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
	; auth.inc: Authentication and Authorization framework
	;

globals
{
	auth_enabled		dq	0	; bool: enable authentication
	auth_type		dq	0	; 0=basic, 1=bearer, 2=apikey
	auth_secret		dq	0	; shared secret for tokens
	auth_timeout		dq	3600	; token expiry in seconds
	authorized_users	dq	0	; map of user credentials
	role_map		dq	0	; map of roles to permissions
}

	; Initialize authentication system
falign
auth$init:
	prolog	auth$init
	cmp	qword [auth_enabled], 0
	je	.skip_init
	call	unsignedmap$new
	mov	[authorized_users], rax
	call	unsignedmap$new
	mov	[role_map], rax
.skip_init:
	epilog

	; Authenticate request with Basic Auth
	; rdi == Authorization header value (base64)
	; Returns: 0 = fail, non-zero = success
falign
auth$basic_auth:
	prolog	auth$basic_auth
	cmp	qword [auth_enabled], 0
	je	.auth_fail
	; decode base64 header
	mov	rsi, rdi
	mov	rdi, 0
	call	base64_latin1$decode_buffer
	test	rax, rax
	jz	.auth_fail
	; check credentials against authorized_users map
	mov	rdi, [authorized_users]
	mov	rsi, rax
	call	unsignedmap$at
	test	rax, rax
	jz	.auth_fail
	mov	rax, 1
	jmp	.done_auth
.auth_fail:
	xor	eax, eax
.done_auth:
	epilog

	; Verify Bearer token
	; rdi == token string
	; Returns: 0 = fail, non-zero = success
falign
auth$bearer_token:
	prolog	auth$bearer_token
	cmp	qword [auth_enabled], 0
	je	.token_fail
	; simple token verification (in production, use JWT)
	mov	rsi, rdi
	mov	rdi, [auth_secret]
	call	string$equals
	test	eax, eax
	jz	.token_fail
	mov	rax, 1
	jmp	.done_token
.token_fail:
	xor	eax, eax
.done_token:
	epilog

	; Verify API Key
	; rdi == API key string
	; Returns: 0 = fail, non-zero = success
falign
auth$api_key:
	prolog	auth$api_key
	cmp	qword [auth_enabled], 0
	je	.key_fail
	mov	rdi, [authorized_users]
	mov	rsi, rdi		; api key as lookup
	call	unsignedmap$at
	test	rax, rax
	jz	.key_fail
	mov	rax, 1
	jmp	.done_key
.key_fail:
	xor	eax, eax
.done_key:
	epilog

	; Check if user has permission
	; rdi == user id, rsi == required permission
	; Returns: 0 = fail, non-zero = success
falign
auth$check_permission:
	prolog	auth$check_permission
	push	rbx r12
	mov	rbx, rdi	; user id
	mov	r12, rsi	; permission
	mov	rdi, [role_map]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.no_permission
	; check if permission is in role
	mov	rdi, rax	; role string
	mov	rsi, r12	; permission
	call	string$contains
	test	eax, eax
	jz	.no_permission
	mov	rax, 1
	jmp	.done_perm
.no_permission:
	xor	eax, eax
.done_perm:
	pop	r12 rbx
	epilog

	; Add authorized user
	; rdi == username, rsi == password_hash
falign
auth$add_user:
	prolog	auth$add_user
	mov	rbx, rdi
	mov	r12, rsi
	mov	rdi, [authorized_users]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Add role with permissions
	; rdi == role name, rsi == permissions string
falign
auth$add_role:
	prolog	auth$add_role
	mov	rbx, rdi
	mov	r12, rsi
	mov	rdi, [role_map]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog
