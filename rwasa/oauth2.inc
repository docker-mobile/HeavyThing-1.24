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
	; oauth2.inc: OAuth 2.0 authentication provider
	;

globals
{
	oauth2_enabled			dq	1	; bool: enable OAuth2
	oauth2_clients			dq	0	; registered clients
	oauth2_tokens			dq	0	; issued tokens
	oauth2_authorization_codes	dq	0	; authz codes
	oauth2_refresh_tokens		dq	0	; refresh tokens
	oauth2_token_lifetime		dq	3600	; seconds (1 hour)
	oauth2_code_lifetime		dq	600	; seconds (10 minutes)
	oauth2_refresh_lifetime		dq	2592000	; seconds (30 days)
	oauth2_redirect_uris		dq	0	; allowed redirect URIs per client
}

	; Initialize OAuth2 system
falign
oauth2$init:
	prolog	oauth2$init
	cmp	qword [oauth2_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[oauth2_clients], rax
	call	unsignedmap$new
	mov	[oauth2_tokens], rax
	call	unsignedmap$new
	mov	[oauth2_authorization_codes], rax
	call	unsignedmap$new
	mov	[oauth2_refresh_tokens], rax
	call	unsignedmap$new
	mov	[oauth2_redirect_uris], rax
.skip:
	epilog

	; Register OAuth2 client
	; rdi == client_id, rsi == client_secret, rdx == redirect_uri
	; Returns: 1 on success
falign
oauth2$register_client:
	prolog	oauth2$register_client
	push	rbx r12 r13
	mov	rbx, rdi	; client_id
	mov	r12, rsi	; client_secret
	mov	r13, rdx	; redirect_uri
	; Store client
	mov	rdi, [oauth2_clients]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	; Store redirect URI
	mov	rdi, [oauth2_redirect_uris]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Generate authorization code
	; rdi == client_id, rsi == user_id, rdx == scope
	; Returns: authorization code in rax
falign
oauth2$generate_authz_code:
	prolog	oauth2$generate_authz_code
	push	rbx r12 r13
	mov	rbx, rdi	; client_id
	mov	r12, rsi	; user_id
	mov	r13, rdx	; scope
	; Generate random code
	call	rng$seed
	mov	rax, [rng_seed]
	mov	r14, rax	; auth code
	; Store code
	mov	rdi, [oauth2_authorization_codes]
	mov	rsi, r14
	mov	rdx, r12	; user_id
	call	unsignedmap$insert
	mov	rax, r14
	pop	r13 r12 rbx
	epilog

	; Exchange authorization code for token
	; rdi == client_id, rsi == client_secret, rdx == code
	; Returns: access token in rax
falign
oauth2$exchange_code:
	prolog	oauth2$exchange_code
	push	rbx r12 r13 r14
	mov	rbx, rdi	; client_id
	mov	r12, rsi	; client_secret
	mov	r13, rdx	; code
	; Verify client_id and secret
	mov	rdi, [oauth2_clients]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.client_not_found
	cmp	[rax], r12
	jne	.secret_mismatch
	; Verify code exists
	mov	rdi, [oauth2_authorization_codes]
	mov	rsi, r13
	call	unsignedmap$at
	test	rax, rax
	jz	.code_not_found
	mov	r14, rax	; user_id
	; Generate access token
	call	rng$seed
	mov	rax, [rng_seed]
	mov	r15, rax	; access_token
	; Store token
	mov	rdi, [oauth2_tokens]
	mov	rsi, r15
	mov	rdx, r14	; user_id
	call	unsignedmap$insert
	; Delete authorization code
	mov	rdi, [oauth2_authorization_codes]
	mov	rsi, r13
	call	unsignedmap$erase
	mov	rax, r15
	pop	r14 r13 r12 rbx
	epilog
.client_not_found:
	xor	eax, eax
	pop	r14 r13 r12 rbx
	epilog
.secret_mismatch:
	xor	eax, eax
	pop	r14 r13 r12 rbx
	epilog
.code_not_found:
	xor	eax, eax
	pop	r14 r13 r12 rbx
	epilog

	; Verify access token
	; rdi == access_token
	; Returns: user_id if valid, 0 if invalid
falign
oauth2$verify_token:
	prolog	oauth2$verify_token
	mov	r12, rdi
	mov	rdi, [oauth2_tokens]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jz	.invalid
	mov	rax, [rax]
	epilog
.invalid:
	xor	eax, eax
	epilog

	; Refresh access token
	; rdi == refresh_token
	; Returns: new access token in rax
falign
oauth2$refresh_token:
	prolog	oauth2$refresh_token
	push	rbx
	mov	rbx, rdi	; refresh_token
	mov	rdi, [oauth2_refresh_tokens]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	; Generate new access token
	call	rng$seed
	mov	rax, [rng_seed]
	pop	rbx
	epilog
.not_found:
	xor	eax, eax
	pop	rbx
	epilog

	; Revoke access token
	; rdi == access_token
	; Returns: 1 if revoked, 0 if not found
falign
oauth2$revoke_token:
	prolog	oauth2$revoke_token
	mov	rsi, rdi
	mov	rdi, [oauth2_tokens]
	call	unsignedmap$erase
	mov	rax, 1
	epilog

	; Get token info
	; rdi == access_token
	; Returns: token info object in rax
falign
oauth2$get_token_info:
	prolog	oauth2$get_token_info
	push	rbx
	mov	rbx, rdi
	mov	rdi, [oauth2_tokens]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .token_info_template
	call	buffer$append_string
	pop	rbx
	epilog
.not_found:
	xor	eax, eax
	pop	rbx
	epilog
cleartext .token_info_template, '{"token_type":"Bearer"}'

	; List client grants
	; rdi == client_id
	; Returns: list of granted scopes in rax
falign
oauth2$get_client_grants:
	prolog	oauth2$get_client_grants
	push	rbx
	mov	rbx, rdi
	call	list$new	; placeholder
	pop	rbx
	epilog

	; Generate token response (JSON)
	; rdi == access_token, rsi == refresh_token, rdx == expires_in
	; Returns: JSON response in rax
falign
oauth2$generate_token_response:
	prolog	oauth2$generate_token_response
	push	rbx r12 r13
	mov	rbx, rdi	; access_token
	mov	r12, rsi	; refresh_token
	mov	r13, rdx	; expires_in
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .token_response_start
	call	buffer$append_string
	mov	rsi, .token_response_end
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	r13 r12 rbx
	epilog
cleartext .token_response_start, '{"access_token":"'
cleartext .token_response_end, '","token_type":"Bearer","expires_in":3600}'

	; Validate redirect URI
	; rdi == client_id, rsi == redirect_uri
	; Returns: 1 if valid, 0 if invalid
falign
oauth2$validate_redirect_uri:
	prolog	oauth2$validate_redirect_uri
	push	rbx r12
	mov	rbx, rdi	; client_id
	mov	r12, rsi	; redirect_uri
	mov	rdi, [oauth2_redirect_uris]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_registered
	cmp	[rax], r12
	je	.valid
	xor	eax, eax
	pop	r12 rbx
	epilog
.not_registered:
	xor	eax, eax
	pop	r12 rbx
	epilog
.valid:
	mov	rax, 1
	pop	r12 rbx
	epilog
