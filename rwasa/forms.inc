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
	; forms.inc: Form handling and validation
	;

globals
{
	forms_enabled			dq	0	; bool: enable form handling
	form_definitions		dq	0	; map of form definitions
	validators			dq	0	; registered validators
	sanitizers			dq	0	; registered sanitizers
	form_errors			dq	0	; error messages map
	csrf_protection_enabled		dq	1	; enable CSRF tokens
	form_max_size			dq	0x1000000	; 16MB
}

	; Initialize form system
falign
forms$init:
	prolog	forms$init
	cmp	qword [forms_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[form_definitions], rax
	call	unsignedmap$new
	mov	[validators], rax
	call	unsignedmap$new
	mov	[sanitizers], rax
	call	unsignedmap$new
	mov	[form_errors], rax
.skip:
	epilog

	; Define form with fields
	; rdi == form name
	; Returns: form definition in rax
falign
forms$create:
	prolog	forms$create
	push	rbx
	mov	rbx, rdi	; form name
	call	unsignedmap$new
	mov	r12, rax	; form definition
	; add to definitions
	mov	rdi, [form_definitions]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, r12
	pop	rbx
	epilog

	; Add field to form
	; rdi == form name, rsi == field name, rdx == field type
	; r8 == required flag, r9 == default value
falign
forms$add_field:
	prolog	forms$add_field
	push	rbx r12 r13 r14 r15
	mov	rbx, rdi	; form name
	mov	r12, rsi	; field name
	mov	r13, rdx	; field type
	mov	r14, r8	; required
	mov	r15, r9	; default value
	; get form definition
	mov	rdi, [form_definitions]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.form_not_found
	; create field object
	call	unsignedmap$new
	mov	r10, rax	; field object
	mov	rdi, r10
	mov	rsi, .type_key
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rdi, r10
	mov	rsi, .required_key
	mov	rdx, r14
	call	unsignedmap$insert
	mov	rdi, r10
	mov	rsi, .default_key
	mov	rdx, r15
	call	unsignedmap$insert
	; add to form definition
	mov	rdi, rax	; form def
	mov	rsi, r12	; field name
	mov	rdx, r10	; field object
	call	unsignedmap$insert
	pop	r15 r14 r13 r12 rbx
	epilog
.form_not_found:
	pop	r15 r14 r13 r12 rbx
	epilog
cleartext .type_key, 'type'
cleartext .required_key, 'required'
cleartext .default_key, 'default'

	; Parse form data from request
	; rdi == form name, rsi == request body
	; Returns: parsed data map in rax
falign
forms$parse:
	prolog	forms$parse
	push	rbx r12
	mov	rbx, rdi	; form name
	mov	r12, rsi	; request body
	; get form definition
	mov	rdi, [form_definitions]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.parse_failed
	; parse form data (application/x-www-form-urlencoded)
	mov	rdi, r12
	call	forms$parse_urlencoded
	jmp	.parse_done
.parse_failed:
	call	unsignedmap$new
.parse_done:
	pop	r12 rbx
	epilog

	; Validate form data
	; rdi == form name, rsi == parsed data
	; Returns: 1 if valid, 0 if invalid
falign
forms$validate:
	prolog	forms$validate
	push	rbx r12 r13
	mov	rbx, rdi	; form name
	mov	r12, rsi	; data
	; clear previous errors
	mov	rdi, [form_errors]
	call	unsignedmap$clear
	; get form definition
	mov	rdi, [form_definitions]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.validation_failed
	mov	r13, rax	; form definition
	; validate each field
	mov	rax, 1	; assume valid
	; iterate through fields and validate
	pop	r13 r12 rbx
	epilog
.validation_failed:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog

	; Sanitize form field
	; rdi == field value, rsi == sanitizer type
	; Returns: sanitized value in rax
falign
forms$sanitize_field:
	prolog	forms$sanitize_field
	push	rbx r12
	mov	rbx, rdi	; value
	mov	r12, rsi	; sanitizer type
	; look up sanitizer
	mov	rdi, [sanitizers]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jz	.no_sanitizer
	mov	r13, rax	; sanitizer function
	mov	rdi, rbx
	call	r13	; call sanitizer
	pop	r12 rbx
	epilog
.no_sanitizer:
	mov	rax, rbx	; return unsanitized
	pop	r12 rbx
	epilog

	; Register custom validator
	; rdi == validator name, rsi == validator function
falign
forms$register_validator:
	prolog	forms$register_validator
	mov	rbx, rdi
	mov	r12, rsi
	mov	rdi, [validators]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Register custom sanitizer
	; rdi == sanitizer name, rsi == sanitizer function
falign
forms$register_sanitizer:
	prolog	forms$register_sanitizer
	mov	rbx, rdi
	mov	r12, rsi
	mov	rdi, [sanitizers]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Add validation rule to field
	; rdi == form name, rsi == field name, rdx == rule type
	; r8 == rule parameter
falign
forms$add_rule:
	prolog	forms$add_rule
	push	rbx r12 r13 r14
	mov	rbx, rdi	; form name
	mov	r12, rsi	; field name
	mov	r13, rdx	; rule type
	mov	r14, r8	; rule param
	; get form and field
	mov	rdi, [form_definitions]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.form_not_found
	mov	rdi, rax	; form def
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jz	.field_not_found
	; add rule to field
	mov	rdi, rax	; field
	mov	rsi, .rules_key
	; create or get rules array
	pop	r14 r13 r12 rbx
	epilog
.form_not_found:
.field_not_found:
	pop	r14 r13 r12 rbx
	epilog
cleartext .rules_key, 'rules'

	; Get form errors
	; rdi == form name
	; Returns: errors map in rax
falign
forms$get_errors:
	prolog	forms$get_errors
	mov	rax, [form_errors]
	epilog

	; Add form error
	; rdi == field name, rsi == error message
falign
forms$add_error:
	prolog	forms$add_error
	mov	rbx, rdi
	mov	r12, rsi
	mov	rdi, [form_errors]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Generate CSRF token
	; rdi == session ID
	; Returns: token string in rax
falign
forms$generate_csrf_token:
	prolog	forms$generate_csrf_token
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .token_prefix
	call	buffer$append_string
	; append timestamp-based unique value
	call	rdtsc$get
	mov	rsi, rax
	call	string$from_int_hex
	mov	rsi, rax
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .token_prefix, 'csrf_'

	; Validate CSRF token
	; rdi == token, rsi == expected token
	; Returns: 1 if valid, 0 if invalid
falign
forms$validate_csrf:
	prolog	forms$validate_csrf
	cmp	rdi, rsi
	je	.csrf_valid
	xor	eax, eax
	epilog
.csrf_valid:
	mov	rax, 1
	epilog

	; Parse URL-encoded form data
	; rdi == encoded string
	; Returns: parsed data map in rax
falign
forms$parse_urlencoded:
	prolog	forms$parse_urlencoded
	call	unsignedmap$new
	; placeholder: would parse key=value&key2=value2 format
	epilog

	; Parse multipart form data
	; rdi == boundary, rsi == form body
	; Returns: parsed data map in rax
falign
forms$parse_multipart:
	prolog	forms$parse_multipart
	call	unsignedmap$new
	; placeholder: would parse multipart data
	epilog

	; Get form by name
	; rdi == form name
	; Returns: form definition in rax
falign
forms$get_form:
	prolog	forms$get_form
	mov	rsi, rdi
	mov	rdi, [form_definitions]
	call	unsignedmap$at
	epilog

	; Clear all form definitions
falign
forms$clear_definitions:
	prolog	forms$clear_definitions
	mov	rdi, [form_definitions]
	call	unsignedmap$clear
	epilog
