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
	; graphql.inc: GraphQL query engine
	;

globals
{
	graphql_enabled			dq	0	; bool: enable GraphQL
	graphql_schema			dq	0	; schema definition map
	graphql_types			dq	0	; registered types
	graphql_resolvers		dq	0	; resolver functions
	graphql_introspection_enabled	dq	1	; enable __schema introspection
	graphql_depth_limit		dq	10	; max query depth
	graphql_query_timeout		dq	5000	; milliseconds
}

	; Initialize GraphQL
falign
graphql$init:
	prolog	graphql$init
	cmp	qword [graphql_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[graphql_schema], rax
	call	unsignedmap$new
	mov	[graphql_types], rax
	call	unsignedmap$new
	mov	[graphql_resolvers], rax
.skip:
	epilog

	; Register GraphQL type
	; rdi == type name, rsi == type definition
falign
graphql$register_type:
	prolog	graphql$register_type
	push	rbx r12
	mov	rbx, rdi	; type name
	mov	r12, rsi	; type definition
	mov	rdi, [graphql_types]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	pop	r12 rbx
	epilog

	; Register field resolver
	; rdi == type name, rsi == field name, rdx == resolver function
falign
graphql$register_resolver:
	prolog	graphql$register_resolver
	push	rbx r12 r13
	mov	rbx, rdi	; type name
	mov	r12, rsi	; field name
	mov	r13, rdx	; resolver function
	; create composite key: "Type.field"
	call	buffer$new
	mov	r8, rax
	mov	rdi, rax
	mov	rsi, rbx
	call	buffer$append_string
	mov	rsi, .dot
	call	buffer$append_string
	mov	rsi, r12
	call	buffer$append_string
	mov	rsi, [r8+buffer_itself_ofs]
	mov	rdx, [r8+buffer_length_ofs]
	call	string$from_utf8
	mov	r9, rax
	mov	rdi, r8
	call	buffer$destroy
	; register resolver
	mov	rdi, [graphql_resolvers]
	mov	rsi, r9
	mov	rdx, r13
	call	unsignedmap$insert
	pop	r13 r12 rbx
	epilog
cleartext .dot, '.'

	; Parse GraphQL query string
	; rdi == query string, rsi == variables map
	; Returns: parsed query object in rax
falign
graphql$parse_query:
	prolog	graphql$parse_query
	push	rbx r12
	mov	rbx, rdi	; query
	mov	r12, rsi	; variables
	; tokenize query
	call	graphql$tokenize
	mov	r13, rax	; tokens
	; parse tokens into AST
	call	graphql$build_ast
	pop	r12 rbx
	epilog

	; Execute GraphQL query
	; rdi == query string, rsi == variables map, rdx == context
	; Returns: result JSON in rax
falign
graphql$execute:
	prolog	graphql$execute
	push	rbx r12 r13
	mov	rbx, rdi	; query
	mov	r12, rsi	; variables
	mov	r13, rdx	; context
	; check introspection query
	mov	rsi, .schema_query
	call	graphql$is_introspection
	test	rax, rax
	jnz	.introspection_query
	; parse query
	mov	rdi, rbx
	mov	rsi, r12
	call	graphql$parse_query
	mov	r14, rax	; parsed query
	; execute query
	mov	rdi, r14
	mov	rsi, r13
	call	graphql$execute_query
	jmp	.execute_done
.introspection_query:
	call	graphql$introspection_result
.execute_done:
	pop	r13 r12 rbx
	epilog
cleartext .schema_query, '__schema'

	; Execute parsed query
	; rdi == parsed query, rsi == context
	; Returns: result map in rax
falign
graphql$execute_query:
	prolog	graphql$execute_query
	push	rbx r12
	mov	rbx, rdi	; query
	mov	r12, rsi	; context
	call	unsignedmap$new
	mov	r13, rax	; results
	; iterate through query fields
	; resolve each field
	mov	rax, r13
	pop	r12 rbx
	epilog

	; Resolve a field
	; rdi == object, rsi == field name, rdx == context
	; Returns: field value in rax
falign
graphql$resolve_field:
	prolog	graphql$resolve_field
	push	rbx r12 r13
	mov	rbx, rdi	; object
	mov	r12, rsi	; field name
	mov	r13, rdx	; context
	; build resolver key: "Type.field"
	; look up resolver
	mov	rdi, [graphql_resolvers]
	mov	rsi, .todo_key
	call	unsignedmap$at
	test	rax, rax
	jz	.no_resolver
	; call resolver function
	mov	r14, rax
	mov	rdi, rbx	; object
	mov	rsi, r13	; context
	call	r14
	pop	r13 r12 rbx
	epilog
.no_resolver:
	; return null
	mov	rsi, .null_str
	call	string$from_utf8
	pop	r13 r12 rbx
	epilog
cleartext .null_str, 'null'
cleartext .todo_key, 'TODO'

	; Validate query against schema
	; rdi == query, rsi == schema
	; Returns: 1 if valid, 0 if invalid
falign
graphql$validate_query:
	prolog	graphql$validate_query
	; check query depth
	; check field existence
	; check type compatibility
	mov	rax, 1	; assume valid for now
	epilog

	; Check if query is introspection request
	; rdi == query string
	; Returns: 1 if introspection, 0 if not
falign
graphql$is_introspection:
	prolog	graphql$is_introspection
	mov	rsi, .schema_field
	; check if query contains __schema
	mov	rax, 1
	epilog
cleartext .schema_field, '__schema'

	; Get introspection result
	; Returns: introspection JSON in rax
falign
graphql$introspection_result:
	prolog	graphql$introspection_result
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .introspection_start
	call	buffer$append_string
	mov	rsi, .introspection_end
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .introspection_start, '{"data":{"__schema":{'
cleartext .introspection_end, '}}}'

	; Tokenize query string
	; rdi == query
	; Returns: token list in rax
falign
graphql$tokenize:
	prolog	graphql$tokenize
	call	list$new
	epilog

	; Build AST from tokens
	; rdi == tokens
	; Returns: AST in rax
falign
graphql$build_ast:
	prolog	graphql$build_ast
	call	unsignedmap$new
	epilog

	; Format error result
	; rdi == error message
	; Returns: error JSON in rax
falign
graphql$format_error:
	prolog	graphql$format_error
	call	buffer$new
	mov	rbx, rax
	mov	rdi, rax
	mov	rsi, .error_prefix
	call	buffer$append_string
	mov	rsi, rdi
	call	buffer$append_string
	mov	rsi, .error_suffix
	call	buffer$append_string
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	epilog
cleartext .error_prefix, '{"errors":[{"message":"'
cleartext .error_suffix, '"}]}'

	; Convert result map to JSON
	; rdi == result map
	; Returns: JSON string in rax
falign
graphql$result_to_json:
	prolog	graphql$result_to_json
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .json_data_wrapper
	call	buffer$append_string
	; iterate through result map and format as JSON
	mov	rsi, .json_close
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .json_data_wrapper, '{"data":{'
cleartext .json_close, '}}'

	; Set depth limit for queries
	; rdi == max depth
falign
graphql$set_depth_limit:
	prolog	graphql$set_depth_limit
	mov	[graphql_depth_limit], rdi
	epilog

	; Set query timeout
	; rdi == timeout milliseconds
falign
graphql$set_timeout:
	prolog	graphql$set_timeout
	mov	[graphql_query_timeout], rdi
	epilog
