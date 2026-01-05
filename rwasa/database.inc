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
	; database.inc: Database abstraction layer
	;

globals
{
	database_enabled		dq	0	; bool: enable database layer
	db_connections			dq	0	; pool of db connections
	db_prepared_stmts		dq	0	; cached prepared statements
	db_transaction_active		dq	0	; active transaction flag
	db_config_host			dq	.default_host
	db_config_port			dq	5432	; default PostgreSQL port
	db_config_user			dq	.default_user
	db_config_password		dq	.default_password
	db_config_database		dq	.default_database
	db_query_timeout		dq	30000	; milliseconds
	db_max_connections		dq	10
	db_connection_count		dq	0
}

	; Initialize database layer
falign
database$init:
	prolog	database$init
	cmp	qword [database_enabled], 0
	je	.skip
	call	list$new
	mov	[db_connections], rax
	call	unsignedmap$new
	mov	[db_prepared_stmts], rax
	mov	qword [db_connection_count], 0
.skip:
	epilog

	; Acquire database connection from pool
	; Returns: connection handle in rax
falign
database$acquire_connection:
	prolog	database$acquire_connection
	cmp	qword [db_connection_count], [db_max_connections]
	jge	.queue_wait
	; create new connection
	mov	rdi, [db_config_host]
	mov	rsi, [db_config_port]
	call	database$connect
	mov	rbx, rax
	inc	qword [db_connection_count]
	mov	rax, rbx
	jmp	.done
.queue_wait:
	; wait for connection to become available
	mov	rdi, [db_connections]
	call	list$pop_front
.done:
	epilog

	; Release connection back to pool
	; rdi == connection handle
falign
database$release_connection:
	prolog	database$release_connection
	mov	rsi, rdi
	mov	rdi, [db_connections]
	call	list$push_back
	epilog

	; Connect to database
	; rdi == host, rsi == port
	; Returns: connection handle in rax
falign
database$connect:
	prolog	database$connect
	push	rbx r12
	mov	rbx, rdi	; host
	mov	r12, rsi	; port
	; placeholder: actual connection logic would go here
	; for now, return non-zero handle
	mov	rax, 0x1000
	pop	r12 rbx
	epilog

	; Execute query
	; rdi == connection, rsi == query string
	; Returns: result handle in rax
falign
database$query:
	prolog	database$query
	push	rbx r12
	mov	rbx, rdi	; connection
	mov	r12, rsi	; query
	; placeholder: would send query to database
	; for now, return dummy result
	call	buffer$new
	mov	rsi, .query_result
	call	buffer$append_string
	pop	r12 rbx
	epilog
cleartext .query_result, '[]'

	; Execute prepared statement
	; rdi == connection, rsi == statement name, rdx == parameters array
	; Returns: result handle in rax
falign
database$execute_prepared:
	prolog	database$execute_prepared
	push	rbx r12 r13
	mov	rbx, rdi	; connection
	mov	r12, rsi	; statement name
	mov	r13, rdx	; parameters
	; check if statement exists in cache
	mov	rdi, [db_prepared_stmts]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jnz	.stmt_cached
	; prepare statement
	call	database$prepare_statement
.stmt_cached:
	; execute with parameters
	call	buffer$new
	pop	r13 r12 rbx
	epilog

	; Prepare statement (caches it)
	; rdi == connection, rsi == statement name, rdx == query
falign
database$prepare_statement:
	prolog	database$prepare_statement
	push	rbx r12 r13
	mov	rbx, rdi
	mov	r12, rsi	; name
	mov	r13, rdx	; query
	; store in prepared statements cache
	mov	rdi, [db_prepared_stmts]
	mov	rsi, r12
	mov	rdx, r13
	call	unsignedmap$insert
	pop	r13 r12 rbx
	epilog

	; Begin transaction
	; rdi == connection
falign
database$begin_transaction:
	prolog	database$begin_transaction
	mov	qword [db_transaction_active], 1
	; send BEGIN to database
	epilog

	; Commit transaction
	; rdi == connection
falign
database$commit_transaction:
	prolog	database$commit_transaction
	mov	qword [db_transaction_active], 0
	; send COMMIT to database
	epilog

	; Rollback transaction
	; rdi == connection
falign
database$rollback_transaction:
	prolog	database$rollback_transaction
	mov	qword [db_transaction_active], 0
	; send ROLLBACK to database
	epilog

	; Get row count from result
	; rdi == result handle
	; Returns: row count in rax
falign
database$result_row_count:
	prolog	database$result_row_count
	; placeholder: would count rows in result
	mov	rax, 1
	epilog

	; Get column value from result
	; rdi == result handle, rsi == row index, rdx == column index
	; Returns: value in rax (as string)
falign
database$result_get_value:
	prolog	database$result_get_value
	call	buffer$new
	mov	rsi, .null_value
	call	buffer$append_string
	epilog
cleartext .null_value, 'NULL'

	; Close result set
	; rdi == result handle
falign
database$result_close:
	prolog	database$result_close
	cmp	rdi, 0
	je	.skip
	mov	rdi, rax
	call	buffer$destroy
.skip:
	epilog

	; Health check database connection
	; rdi == connection
	; Returns: 1 if healthy, 0 if not
falign
database$health_check:
	prolog	database$health_check
	push	rdi
	mov	rsi, .health_query
	call	database$query
	test	rax, rax
	jnz	.healthy
	xor	eax, eax
	pop	rdi
	epilog
.healthy:
	mov	rdi, rax
	call	database$result_close
	mov	rax, 1
	pop	rdi
	epilog
cleartext .health_query, 'SELECT 1'

	; Cleanup/close connection
	; rdi == connection
falign
database$close:
	prolog	database$close
	; close connection to database
	dec	qword [db_connection_count]
	epilog
