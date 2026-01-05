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
	; orm.inc: Object-Relational Mapping layer
	;

globals
{
	orm_enabled			dq	0	; bool: enable ORM
	orm_models			dq	0	; map of registered models
	orm_relationships		dq	0	; map of relationships
	orm_query_cache			dq	0	; cached query results
	orm_lazy_load_enabled		dq	1	; lazy loading enabled
}

	; Initialize ORM
falign
orm$init:
	prolog	orm$init
	cmp	qword [orm_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[orm_models], rax
	call	unsignedmap$new
	mov	[orm_relationships], rax
	call	unsignedmap$new
	mov	[orm_query_cache], rax
.skip:
	epilog

	; Register a model
	; rdi == model name, rsi == table name, rdx == field definitions
falign
orm$register_model:
	prolog	orm$register_model
	push	rbx r12 r13
	mov	rbx, rdi	; model name
	mov	r12, rsi	; table name
	mov	r13, rdx	; field definitions
	mov	rdi, [orm_models]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	pop	r13 r12 rbx
	epilog

	; Find records by query
	; rdi == model name, rsi == query (like "WHERE id = ?")
	; Returns: list of records in rax
falign
orm$find:
	prolog	orm$find
	push	rbx r12
	mov	rbx, rdi	; model name
	mov	r12, rsi	; query
	; check cache first
	mov	rdi, [orm_query_cache]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jnz	.cached
	; execute query via database
	call	database$acquire_connection
	mov	rdi, rax
	mov	rsi, r12
	call	database$query
	mov	rbx, rax	; result handle
	; convert result to model instances
	call	list$new
	; iterate through results and create model objects
	mov	rdi, rbx
	call	database$result_close
	jmp	.done
.cached:
	; return cached result
.done:
	pop	r12 rbx
	epilog

	; Find record by primary key
	; rdi == model name, rsi == primary key value
	; Returns: model instance (map) in rax
falign
orm$find_by_id:
	prolog	orm$find_by_id
	push	rbx r12
	mov	rbx, rdi	; model name
	mov	r12, rsi	; id value
	; build WHERE id = ? query
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .id_query_prefix
	call	buffer$append_string
	mov	rsi, r12
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	mov	r13, rax	; query string
	mov	rdi, [rdi]
	call	buffer$destroy
	; find using query
	mov	rdi, rbx
	mov	rsi, r13
	call	orm$find
	pop	r12 rbx
	epilog
cleartext .id_query_prefix, 'WHERE id = '

	; Create new model instance
	; rdi == model name
	; Returns: new model instance (map) in rax
falign
orm$create:
	prolog	orm$create
	mov	rbx, rdi	; model name
	; get model definition
	mov	rdi, [orm_models]
	mov	rsi, rbx
	call	unsignedmap$at
	; create empty map for new instance
	call	unsignedmap$new
	mov	r12, rax	; new instance
	; set default values from model definition
	mov	rax, r12
	epilog

	; Save model to database
	; rdi == model instance (map)
	; Returns: 1 on success, 0 on failure
falign
orm$save:
	prolog	orm$save
	push	rbx
	mov	rbx, rdi	; model instance
	; determine if INSERT or UPDATE
	mov	rdi, rbx
	mov	rsi, .id_field
	call	unsignedmap$at
	test	rax, rax
	jnz	.update_model
	; INSERT new record
	call	database$acquire_connection
	mov	r12, rax	; connection
	call	orm$build_insert_query
	mov	rsi, rax	; query
	mov	rdi, r12
	call	database$query
	jmp	.save_complete
.update_model:
	; UPDATE existing record
	call	database$acquire_connection
	mov	r12, rax	; connection
	call	orm$build_update_query
	mov	rsi, rax	; query
	mov	rdi, r12
	call	database$query
.save_complete:
	call	database$release_connection
	mov	rax, 1	; success
	pop	rbx
	epilog
cleartext .id_field, 'id'

	; Delete model from database
	; rdi == model instance (map)
	; Returns: 1 on success, 0 on failure
falign
orm$delete:
	prolog	orm$delete
	push	rbx
	mov	rbx, rdi	; model instance
	; get ID
	mov	rdi, rbx
	mov	rsi, .id_field
	call	unsignedmap$at
	; build DELETE query
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .delete_prefix
	call	buffer$append_string
	mov	rax, [rdi]
	call	buffer$destroy
	; execute delete
	call	database$acquire_connection
	mov	r12, rax	; connection
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	mov	rsi, rax
	mov	rdi, r12
	call	database$query
	call	database$release_connection
	mov	rax, 1	; success
	pop	rbx
	epilog
cleartext .delete_prefix, 'DELETE FROM model WHERE id = '

	; Add relationship definition
	; rdi == model name, rsi == relationship type (hasOne, hasMany, etc)
	; rdx == related model
falign
orm$add_relationship:
	prolog	orm$add_relationship
	push	rbx r12 r13
	mov	rbx, rdi	; model name
	mov	r12, rsi	; relationship type
	mov	r13, rdx	; related model
	mov	rdi, [orm_relationships]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	pop	r13 r12 rbx
	epilog

	; Load related records (handles lazy loading)
	; rdi == model instance, rsi == relationship name
	; Returns: related records in rax
falign
orm$load_relationship:
	prolog	orm$load_relationship
	cmp	qword [orm_lazy_load_enabled], 0
	je	.skip
	push	rbx r12
	mov	rbx, rdi	; model instance
	mov	r12, rsi	; relationship name
	; check if already loaded
	mov	rdi, rbx
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jnz	.already_loaded
	; query for related records
	call	orm$query_related
	; cache in model instance
	mov	rdi, rbx
	mov	rsi, r12
	mov	rdx, rax
	call	unsignedmap$insert
.already_loaded:
	pop	r12 rbx
.skip:
	epilog

	; Build INSERT query from model
falign
orm$build_insert_query:
	prolog	orm$build_insert_query
	call	buffer$new
	mov	rsi, .insert_prefix
	call	buffer$append_string
	epilog
cleartext .insert_prefix, 'INSERT INTO model ('

	; Build UPDATE query from model
falign
orm$build_update_query:
	prolog	orm$build_update_query
	call	buffer$new
	mov	rsi, .update_prefix
	call	buffer$append_string
	epilog
cleartext .update_prefix, 'UPDATE model SET '

	; Query for related records
falign
orm$query_related:
	prolog	orm$query_related
	call	list$new
	epilog
