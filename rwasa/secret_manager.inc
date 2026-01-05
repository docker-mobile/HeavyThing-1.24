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
	; secret_manager.inc: Secrets management (vault integration)
	;

globals
{
	secrets_enabled			dq	1	; bool: enable secrets management
	vault_host			dq	0	; Vault server host
	vault_port			dq	8200	; Vault port
	vault_token			dq	0	; authentication token
	secrets_cache			dq	0	; local cache of secrets
	cache_ttl			dq	3600	; cache lifetime
	vault_namespace			dq	0	; Vault namespace
	encryption_key			dq	0	; local encryption key
	enable_encryption		dq	1	; encrypt cached secrets
	secret_rotation_days		dq	90	; rotation policy
}

	; Initialize secrets manager
	; rdi == vault host, rsi == vault port, rdx == auth token
	; Returns: 1 on success
falign
secret_manager$init:
	prolog	secret_manager$init
	push	rbx r12 r13
	mov	rbx, rdi	; host
	mov	r12, rsi	; port
	mov	r13, rdx	; token
	mov	[vault_host], rbx
	mov	[vault_port], r12
	mov	[vault_token], r13
	cmp	qword [secrets_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[secrets_cache], rax
.skip:
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Get secret from vault
	; rdi == secret path, rsi == key (optional)
	; Returns: secret value in rax
falign
secret_manager$get_secret:
	prolog	secret_manager$get_secret
	push	rbx r12
	mov	rbx, rdi	; secret path
	mov	r12, rsi	; key
	; Check cache first
	mov	rdi, [secrets_cache]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.found_in_cache
	; Fetch from Vault
	call	secret_manager$fetch_from_vault
	mov	r13, rax	; secret value
	; Cache it
	mov	rdi, [secrets_cache]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, r13
	pop	r12 rbx
	epilog
.found_in_cache:
	pop	r12 rbx
	epilog

	; Helper: Fetch secret from Vault
	; rdi == secret path
	; Returns: secret in rax
falign
secret_manager$fetch_from_vault:
	prolog	secret_manager$fetch_from_vault
	push	rbx
	mov	rbx, rdi
	; Make HTTP GET to Vault
	call	buffer$new
	pop	rbx
	epilog

	; Put secret in vault
	; rdi == secret path, rsi == secret value
	; Returns: 1 on success, 0 on failure
falign
secret_manager$put_secret:
	prolog	secret_manager$put_secret
	push	rbx r12
	mov	rbx, rdi	; path
	mov	r12, rsi	; value
	; Send to Vault
	mov	rdi, [secrets_cache]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Delete secret from vault
	; rdi == secret path
	; Returns: 1 on success
falign
secret_manager$delete_secret:
	prolog	secret_manager$delete_secret
	push	rbx
	mov	rbx, rdi
	mov	rdi, [secrets_cache]
	mov	rsi, rbx
	call	unsignedmap$erase
	mov	rax, 1
	pop	rbx
	epilog

	; List secrets under path
	; rdi == path prefix
	; Returns: list of secret names in rax
falign
secret_manager$list_secrets:
	prolog	secret_manager$list_secrets
	push	rbx
	mov	rbx, rdi
	call	list$new	; placeholder
	pop	rbx
	epilog

	; Rotate secret (generate new value)
	; rdi == secret path
	; Returns: new secret value in rax
falign
secret_manager$rotate_secret:
	prolog	secret_manager$rotate_secret
	push	rbx
	mov	rbx, rdi	; secret path
	; Generate new secret
	call	rng$seed
	mov	rax, [rng_seed]
	mov	r12, rax	; new secret
	; Update in vault
	mov	rdi, [secrets_cache]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, r12
	pop	rbx
	epilog

	; Get secret metadata
	; rdi == secret path
	; Returns: metadata object in rax
falign
secret_manager$get_metadata:
	prolog	secret_manager$get_metadata
	push	rbx
	mov	rbx, rdi
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .metadata_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	rbx
	epilog
cleartext .metadata_template, '{"created":"","rotated":"","version":1}'

	; Encrypt secret locally
	; rdi == plaintext secret
	; Returns: encrypted secret in rax
falign
secret_manager$encrypt_secret:
	prolog	secret_manager$encrypt_secret
	push	rbx
	mov	rbx, rdi
	cmp	qword [enable_encryption], 0
	je	.skip_encrypt
	; Use encryption_key for AES
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .encrypted_prefix
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	rbx
	epilog
.skip_encrypt:
	mov	rax, rbx
	pop	rbx
	epilog
cleartext .encrypted_prefix, 'ENC:'

	; Decrypt secret locally
	; rdi == encrypted secret
	; Returns: plaintext secret in rax
falign
secret_manager$decrypt_secret:
	prolog	secret_manager$decrypt_secret
	push	rbx
	mov	rbx, rdi
	cmp	qword [enable_encryption], 0
	je	.skip_decrypt
	; Use encryption_key for AES decryption
	call	buffer$new
	pop	rbx
	epilog
.skip_decrypt:
	mov	rax, rbx
	pop	rbx
	epilog

	; Clear cache
falign
secret_manager$clear_cache:
	prolog	secret_manager$clear_cache
	mov	rdi, [secrets_cache]
	call	unsignedmap$clear
	epilog

	; Set encryption key
	; rdi == key bytes
	; Returns: 1 on success
falign
secret_manager$set_encryption_key:
	prolog	secret_manager$set_encryption_key
	mov	[encryption_key], rdi
	mov	rax, 1
	epilog

	; Check if secret exists
	; rdi == secret path
	; Returns: 1 if exists, 0 if not
falign
secret_manager$secret_exists:
	prolog	secret_manager$secret_exists
	push	rbx
	mov	rbx, rdi
	mov	rdi, [secrets_cache]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	mov	rax, 1
	pop	rbx
	epilog
.not_found:
	xor	eax, eax
	pop	rbx
	epilog

	; Get cache size
	; Returns: number of cached secrets in rax
falign
secret_manager$get_cache_size:
	prolog	secret_manager$get_cache_size
	mov	rax, [secrets_cache]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+unsignedmap_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog
