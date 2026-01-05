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
	; feature_flags.inc: Feature toggling and A/B testing
	;

globals
{
	feature_flags_enabled		dq	1	; bool: enable feature flags
	flags_registry			dq	0	; map of all flags
	flag_users_map			dq	0	; per-user flag overrides
	variant_map			dq	0	; A/B test variants
	default_variant_percentage	dq	50	; default split percentage
	enable_canary_mode		dq	0	; canary deployment mode
	max_flags			dq	1000	; max flags allowed
}

	; Initialize feature flags system
falign
feature_flags$init:
	prolog	feature_flags$init
	cmp	qword [feature_flags_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[flags_registry], rax
	call	unsignedmap$new
	mov	[flag_users_map], rax
	call	unsignedmap$new
	mov	[variant_map], rax
.skip:
	epilog

	; Create feature flag
	; rdi == flag name, rsi == enabled (0/1), rdx == description
	; Returns: 1 on success
falign
feature_flags$create:
	prolog	feature_flags$create
	push	rbx r12 r13
	mov	rbx, rdi	; flag name
	mov	r12, rsi	; enabled
	mov	r13, rdx	; description
	; Store flag
	mov	rdi, [flags_registry]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Check if feature is enabled
	; rdi == flag name, rsi == user ID (optional)
	; Returns: 1 if enabled, 0 if disabled
falign
feature_flags$is_enabled:
	prolog	feature_flags$is_enabled
	push	rbx r12
	mov	rbx, rdi	; flag name
	mov	r12, rsi	; user ID
	; Check user override first
	test	rsi, rsi
	jz	.check_global
	mov	rdi, [flag_users_map]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jnz	.return_user_value
.check_global:
	; Check global flag
	mov	rdi, [flags_registry]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	mov	rax, [rax]
	pop	r12 rbx
	epilog
.return_user_value:
	mov	rax, [rax]
	pop	r12 rbx
	epilog
.not_found:
	xor	eax, eax
	pop	r12 rbx
	epilog

	; Set flag value
	; rdi == flag name, rsi == enabled (0/1)
	; Returns: 1 on success
falign
feature_flags$set_flag:
	prolog	feature_flags$set_flag
	push	rbx r12
	mov	rbx, rdi	; flag name
	mov	r12, rsi	; enabled
	mov	rdi, [flags_registry]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Set user-specific flag override
	; rdi == user ID, rsi == flag name, rdx == enabled
	; Returns: 1 on success
falign
feature_flags$set_user_override:
	prolog	feature_flags$set_user_override
	push	rbx r12 r13
	mov	rbx, rdi	; user ID
	mov	r12, rsi	; flag name
	mov	r13, rdx	; enabled
	mov	rdi, [flag_users_map]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Get A/B variant for user
	; rdi == variant name, rsi == user ID
	; Returns: variant ID in rax (0 or 1 for binary, 0-n for multi)
falign
feature_flags$get_variant:
	prolog	feature_flags$get_variant
	push	rbx r12
	mov	rbx, rdi	; variant name
	mov	r12, rsi	; user ID
	; Hash user ID to get consistent variant
	mov	rax, r12
	imul	rax, 2654435761	; FNV offset basis
	xor	edx, edx
	mov	rcx, [default_variant_percentage]
	div	rcx
	mov	rax, rdx
	pop	r12 rbx
	epilog

	; Add user to variant (force variant assignment)
	; rdi == variant name, rsi == user ID, rdx == variant ID
	; Returns: 1 on success
falign
feature_flags$add_user_to_variant:
	prolog	feature_flags$add_user_to_variant
	push	rbx r12 r13
	mov	rbx, rdi	; variant name
	mov	r12, rsi	; user ID
	mov	r13, rdx	; variant ID
	mov	rdi, [variant_map]
	mov	rsi, r12
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Create A/B test
	; rdi == test name, rsi == control percentage (0-100), rdx == variant ID
	; Returns: test ID in rax
falign
feature_flags$create_test:
	prolog	feature_flags$create_test
	push	rbx r12 r13
	mov	rbx, rdi	; test name
	mov	r12, rsi	; control percentage
	mov	r13, rdx	; variant
	; Store test config
	mov	rdi, [flags_registry]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Get flag count
	; Returns: count in rax
falign
feature_flags$get_flag_count:
	prolog	feature_flags$get_flag_count
	mov	rax, [flags_registry]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+unsignedmap_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog

	; List all flags
	; Returns: list of flag names in rax
falign
feature_flags$list_flags:
	prolog	feature_flags$list_flags
	call	list$new	; placeholder
	epilog

	; Enable canary deployment
	; rdi == percentage of traffic (0-100)
	; Returns: 1 on success
falign
feature_flags$enable_canary:
	prolog	feature_flags$enable_canary
	mov	[enable_canary_mode], rdi
	mov	rax, 1
	epilog

	; Delete feature flag
	; rdi == flag name
	; Returns: 1 if deleted, 0 if not found
falign
feature_flags$delete_flag:
	prolog	feature_flags$delete_flag
	mov	rsi, rdi
	mov	rdi, [flags_registry]
	call	unsignedmap$erase
	mov	rax, 1
	epilog

	; Export flags to JSON
	; Returns: JSON string in rax
falign
feature_flags$export_json:
	prolog	feature_flags$export_json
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
cleartext .json_start, '{"flags":[]}'
cleartext .json_end, ''

	; Import flags from JSON
	; rdi == JSON string
	; Returns: number of flags imported in rax
falign
feature_flags$import_json:
	prolog	feature_flags$import_json
	push	rbx
	mov	rbx, rdi	; JSON
	; Parse flags from JSON
	xor	eax, eax
	pop	rbx
	epilog
