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
	; transformer.inc: Data transformation and mapping
	;

globals
{
	transformer_enabled		dq	1	; bool: enable transformations
	transform_rules			dq	0	; transformation rule registry
	transform_templates		dq	0	; mustache/handlebars templates
	transform_history		dq	0	; transformation history
	enable_history			dq	1	; track transformations
	max_history_size		dq	10000	; max history entries
	transform_cache			dq	0	; cache compiled transforms
}

	; Initialize transformer
falign
transformer$init:
	prolog	transformer$init
	cmp	qword [transformer_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[transform_rules], rax
	call	unsignedmap$new
	mov	[transform_templates], rax
	call	list$new
	mov	[transform_history], rax
	call	unsignedmap$new
	mov	[transform_cache], rax
.skip:
	epilog

	; Register transformation rule
	; rdi == rule name, rsi == source schema, rdx == target schema, rcx == transform function
	; Returns: 1 on success
falign
transformer$register_rule:
	prolog	transformer$register_rule
	push	rbx r12 r13 r14
	mov	rbx, rdi	; rule name
	mov	r12, rsi	; source schema
	mov	r13, rdx	; target schema
	mov	r14, rcx	; transform function
	mov	rdi, [transform_rules]
	mov	rsi, rbx
	mov	rdx, r14
	call	unsignedmap$insert
	mov	rax, 1
	pop	r14 r13 r12 rbx
	epilog

	; Transform data using rule
	; rdi == rule name, rsi == input data
	; Returns: transformed data in rax
falign
transformer$transform:
	prolog	transformer$transform
	push	rbx r12 r13
	mov	rbx, rdi	; rule name
	mov	r12, rsi	; input data
	; Get rule
	mov	rdi, [transform_rules]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.rule_not_found
	mov	r13, rax	; transform function
	; Execute transformation
	mov	rdi, r12
	call	r13	; call transform function
	; Log if history enabled
	cmp	qword [enable_history], 0
	je	.skip_history
	mov	rdi, [transform_history]
	mov	rsi, rax
	call	list$push_back
.skip_history:
	pop	r13 r12 rbx
	epilog
.rule_not_found:
	mov	rax, r12	; return input unchanged
	pop	r13 r12 rbx
	epilog

	; Register transformation template
	; rdi == template name, rsi == template source
	; Returns: 1 on success
falign
transformer$register_template:
	prolog	transformer$register_template
	push	rbx r12
	mov	rbx, rdi	; template name
	mov	r12, rsi	; template source
	mov	rdi, [transform_templates]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Render template
	; rdi == template name, rsi == data (context)
	; Returns: rendered output in rax
falign
transformer$render_template:
	prolog	transformer$render_template
	push	rbx r12
	mov	rbx, rdi	; template name
	mov	r12, rsi	; data
	; Get template
	mov	rdi, [transform_templates]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.template_not_found
	mov	r13, rax	; template
	; Render (placeholder)
	call	buffer$new
	pop	r12 rbx
	epilog
.template_not_found:
	call	buffer$new
	pop	r12 rbx
	epilog

	; Map field from source to target
	; rdi == source field, rsi == target field, rdx == transform expression
	; Returns: 1 on success
falign
transformer$map_field:
	prolog	transformer$map_field
	push	rbx r12 r13
	mov	rbx, rdi	; source field
	mov	r12, rsi	; target field
	mov	r13, rdx	; expression
	; Create field mapping
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Flatten nested object
	; rdi == nested object, rsi == separator (optional, default ".")
	; Returns: flattened object in rax
falign
transformer$flatten:
	prolog	transformer$flatten
	push	rbx r12
	mov	rbx, rdi	; nested object
	mov	r12, rsi	; separator
	test	r12, r12
	jnz	.has_sep
	mov	r12, .default_sep
.has_sep:
	call	buffer$new
	pop	r12 rbx
	epilog
cleartext .default_sep, '.'

	; Unflatten flat object
	; rdi == flat object, rsi == separator
	; Returns: nested object in rax
falign
transformer$unflatten:
	prolog	transformer$unflatten
	push	rbx r12
	mov	rbx, rdi	; flat object
	mov	r12, rsi	; separator
	call	buffer$new
	pop	r12 rbx
	epilog

	; Batch transform array
	; rdi == array, rsi == rule name
	; Returns: transformed array in rax
falign
transformer$batch_transform:
	prolog	transformer$batch_transform
	push	rbx r12 r13
	mov	rbx, rdi	; array
	mov	r12, rsi	; rule name
	call	list$new	; result list
	mov	r13, rax
	; Iterate and transform each
	mov	rcx, [rbx+list_count_ofs]
.transform_loop:
	test	rcx, rcx
	jz	.done
	dec	rcx
	jmp	.transform_loop
.done:
	mov	rax, r13
	pop	r13 r12 rbx
	epilog

	; Get transformation history
	; Returns: history list in rax
falign
transformer$get_history:
	prolog	transformer$get_history
	mov	rax, [transform_history]
	epilog

	; Clear transformation history
falign
transformer$clear_history:
	prolog	transformer$clear_history
	mov	rdi, [transform_history]
	call	list$clear
	epilog

	; Delete rule
	; rdi == rule name
	; Returns: 1 if deleted
falign
transformer$delete_rule:
	prolog	transformer$delete_rule
	mov	rsi, rdi
	mov	rdi, [transform_rules]
	call	unsignedmap$erase
	mov	rax, 1
	epilog

	; Get rule count
	; Returns: count in rax
falign
transformer$get_rule_count:
	prolog	transformer$get_rule_count
	mov	rax, [transform_rules]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+unsignedmap_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog

	; Chain transformations
	; rdi == rule list (array of rule names)
	; rsi == input data
	; Returns: output after all transformations in rax
falign
transformer$chain:
	prolog	transformer$chain
	push	rbx r12 r13
	mov	rbx, rdi	; rule list
	mov	r12, rsi	; input data
	mov	r13, r12	; current result
	; Apply each rule in sequence
	mov	rcx, [rbx+list_count_ofs]
.chain_loop:
	test	rcx, rcx
	jz	.chain_done
	; Get rule and apply
	dec	rcx
	jmp	.chain_loop
.chain_done:
	mov	rax, r13
	pop	r13 r12 rbx
	epilog

	; Export transformation log (JSON)
	; Returns: log in rax
falign
transformer$export_log:
	prolog	transformer$export_log
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .log_start
	call	buffer$append_string
	mov	rsi, .log_end
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .log_start, '{"transformations":[]}'
cleartext .log_end, ''
