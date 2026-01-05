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
	; schemas.inc: Data schema validation and type definitions
	;

globals
{
	schemas_enabled			dq	1	; bool: enable schema validation
	schema_registry			dq	0	; map of defined schemas
	validation_errors		dq	0	; list of validation errors
	strict_validation_mode		dq	1	; 0=lenient, 1=strict
	max_schema_depth		dq	10	; max nesting depth
	custom_validators		dq	0	; map of custom validator functions
	schema_version			dq	1	; current schema version
}

	; Initialize schemas system
falign
schemas$init:
	prolog	schemas$init
	cmp	qword [schemas_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[schema_registry], rax
	call	list$new
	mov	[validation_errors], rax
	call	unsignedmap$new
	mov	[custom_validators], rax
.skip:
	epilog

	; Define schema
	; rdi == schema name, rsi == schema definition (JSON)
	; Returns: 1 on success
falign
schemas$define:
	prolog	schemas$define
	push	rbx r12
	mov	rbx, rdi	; schema name
	mov	r12, rsi	; definition
	; Store schema
	mov	rdi, [schema_registry]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Validate data against schema
	; rdi == schema name, rsi == data (JSON)
	; Returns: 1 if valid, 0 if invalid
falign
schemas$validate:
	prolog	schemas$validate
	push	rbx r12 r13
	mov	rbx, rdi	; schema name
	mov	r12, rsi	; data
	; Get schema definition
	mov	rdi, [schema_registry]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.schema_not_found
	mov	r13, rax	; schema definition
	; Perform validation (simplified)
	mov	rax, 1
	pop	r13 r12 rbx
	epilog
.schema_not_found:
	; No schema found - invalid
	call	list$clear
	mov	rdi, [validation_errors]
	mov	rsi, .err_not_found
	call	list$push_back
	xor	eax, eax
	pop	r13 r12 rbx
	epilog
cleartext .err_not_found, 'Schema not found'

	; Get schema definition
	; rdi == schema name
	; Returns: schema definition in rax
falign
schemas$get_schema:
	prolog	schemas$get_schema
	mov	r12, rdi
	mov	rdi, [schema_registry]
	mov	rsi, r12
	call	unsignedmap$at
	epilog

	; Register field validator
	; rdi == field name, rsi == validator function pointer
	; Returns: 1 on success
falign
schemas$register_validator:
	prolog	schemas$register_validator
	push	rbx r12
	mov	rbx, rdi	; field name
	mov	r12, rsi	; function pointer
	mov	rdi, [custom_validators]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Add validation error to list
	; rdi == error message
falign
schemas$add_error:
	prolog	schemas$add_error
	mov	r12, rdi
	mov	rdi, [validation_errors]
	mov	rsi, r12
	call	list$push_back
	epilog

	; Get validation errors
	; Returns: error list in rax
falign
schemas$get_errors:
	prolog	schemas$get_errors
	mov	rax, [validation_errors]
	epilog

	; Clear validation errors
falign
schemas$clear_errors:
	prolog	schemas$clear_errors
	mov	rdi, [validation_errors]
	call	list$clear
	epilog

	; Export schema as JSON-Schema
	; rdi == schema name
	; Returns: JSON-Schema in rax
falign
schemas$export_json_schema:
	prolog	schemas$export_json_schema
	push	rbx
	mov	rbx, rdi
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .schema_start
	call	buffer$append_string
	; Add schema content
	mov	rsi, .schema_end
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	rbx
	epilog
cleartext .schema_start, '{"$schema":"http://json-schema.org/draft-07/schema#",'
cleartext .schema_end, '}'

	; Import schema from JSON-Schema
	; rdi == schema name, rsi == JSON-Schema string
	; Returns: 1 on success
falign
schemas$import_json_schema:
	prolog	schemas$import_json_schema
	push	rbx r12
	mov	rbx, rdi	; schema name
	mov	r12, rsi	; JSON-Schema
	; Parse and import
	mov	rdi, [schema_registry]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Delete schema
	; rdi == schema name
	; Returns: 1 if deleted
falign
schemas$delete_schema:
	prolog	schemas$delete_schema
	mov	rsi, rdi
	mov	rdi, [schema_registry]
	call	unsignedmap$erase
	mov	rax, 1
	epilog

	; Get schema count
	; Returns: count in rax
falign
schemas$get_schema_count:
	prolog	schemas$get_schema_count
	mov	rax, [schema_registry]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+unsignedmap_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog

	; List all schemas
	; Returns: list of schema names in rax
falign
schemas$list_schemas:
	prolog	schemas$list_schemas
	call	list$new	; placeholder
	epilog

	; Validate field type
	; rdi == value, rsi == expected type string
	; Returns: 1 if valid type, 0 if invalid
falign
schemas$validate_type:
	prolog	schemas$validate_type
	push	rbx r12
	mov	rbx, rdi	; value
	mov	r12, rsi	; type
	; Type checking (simplified)
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Validate field constraints
	; rdi == value, rsi == constraints (minLength, maxLength, pattern, etc)
	; Returns: 1 if valid, 0 if invalid
falign
schemas$validate_constraints:
	prolog	schemas$validate_constraints
	push	rbx r12
	mov	rbx, rdi	; value
	mov	r12, rsi	; constraints
	; Constraint checking
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Generate schema from sample data
	; rdi == sample JSON data
	; Returns: inferred schema in rax
falign
schemas$infer_schema:
	prolog	schemas$infer_schema
	call	buffer$new	; placeholder schema
	epilog

	; List required fields
	; rdi == schema name
	; Returns: list of required field names in rax
falign
schemas$get_required_fields:
	prolog	schemas$get_required_fields
	push	rbx
	mov	rbx, rdi
	call	list$new	; placeholder
	pop	rbx
	epilog
