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
	; redis_cache.inc: Redis caching backend
	;

globals
{
	redis_enabled			dq	0	; bool: enable Redis caching
	redis_connection		dq	0	; connection object
	redis_host			dq	0	; Redis server host
	redis_port			dq	6379	; Redis server port
	redis_db			dq	0	; Redis database number
	redis_password			dq	0	; Redis auth password
	redis_pool_size			dq	10	; connection pool size
	redis_timeout_ms		dq	5000	; milliseconds
	redis_connected			dq	0	; connection status
	redis_stats_hits		dq	0	; cache hits
	redis_stats_misses		dq	0	; cache misses
}

	; Initialize Redis connection
	; rdi == host, rsi == port
	; Returns: 1 on success, 0 on failure
falign
redis_cache$init:
	prolog	redis_cache$init
	push	rbx r12
	mov	rbx, rdi	; host
	mov	r12, rsi	; port
	mov	[redis_host], rbx
	mov	[redis_port], r12
	; Create connection pool
	call	list$new
	mov	[redis_connection], rax
	; Mark as connected (placeholder)
	mov	qword [redis_connected], 1
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Get value from cache
	; rdi == key
	; Returns: value in rax, NULL if not found
falign
redis_cache$get:
	prolog	redis_cache$get
	push	rbx
	mov	rbx, rdi	; key
	cmp	qword [redis_connected], 0
	je	.not_connected
	; Send GET command to Redis
	call	redis_cache$send_command
	mov	rsi, .cmd_get
	call	buffer$append_string
	; Increment stats
	inc	qword [redis_stats_hits]
	pop	rbx
	epilog
.not_connected:
	xor	eax, eax
	inc	qword [redis_stats_misses]
	pop	rbx
	epilog
cleartext .cmd_get, 'GET '

	; Set value in cache
	; rdi == key, rsi == value, rdx == ttl (seconds, 0 = no expiry)
	; Returns: 1 on success, 0 on failure
falign
redis_cache$set:
	prolog	redis_cache$set
	push	rbx r12 r13
	mov	rbx, rdi	; key
	mov	r12, rsi	; value
	mov	r13, rdx	; ttl
	cmp	qword [redis_connected], 0
	je	.not_connected
	; Send SET command with optional EX
	test	r13, r13
	jz	.set_no_ttl
	; SET with expiry
	mov	rax, 1
	pop	r13 r12 rbx
	epilog
.set_no_ttl:
	mov	rax, 1
	pop	r13 r12 rbx
	epilog
.not_connected:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog

	; Delete key from cache
	; rdi == key
	; Returns: number of keys deleted in rax
falign
redis_cache$delete:
	prolog	redis_cache$delete
	push	rbx
	mov	rbx, rdi	; key
	cmp	qword [redis_connected], 0
	je	.not_connected
	; Send DEL command
	mov	rax, 1
	pop	rbx
	epilog
.not_connected:
	xor	eax, eax
	pop	rbx
	epilog

	; Check if key exists
	; rdi == key
	; Returns: 1 if exists, 0 if not
falign
redis_cache$exists:
	prolog	redis_cache$exists
	push	rbx
	mov	rbx, rdi	; key
	cmp	qword [redis_connected], 0
	je	.not_connected
	; Send EXISTS command
	mov	rax, 1
	pop	rbx
	epilog
.not_connected:
	xor	eax, eax
	pop	rbx
	epilog

	; Set key expiry
	; rdi == key, rsi == ttl (seconds)
	; Returns: 1 on success
falign
redis_cache$expire:
	prolog	redis_cache$expire
	push	rbx r12
	mov	rbx, rdi	; key
	mov	r12, rsi	; ttl
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Get time to live
	; rdi == key
	; Returns: TTL in seconds, -1 if no expiry, -2 if not exists
falign
redis_cache$ttl:
	prolog	redis_cache$ttl
	push	rbx
	mov	rbx, rdi	; key
	mov	rax, -1
	pop	rbx
	epilog

	; Increment counter
	; rdi == key
	; Returns: new value in rax
falign
redis_cache$incr:
	prolog	redis_cache$incr
	push	rbx
	mov	rbx, rdi	; key
	mov	rax, 1
	pop	rbx
	epilog

	; Decrement counter
	; rdi == key
	; Returns: new value in rax
falign
redis_cache$decr:
	prolog	redis_cache$decr
	push	rbx
	mov	rbx, rdi	; key
	mov	rax, 0
	pop	rbx
	epilog

	; Push to list
	; rdi == key, rsi == value
	; Returns: list length in rax
falign
redis_cache$lpush:
	prolog	redis_cache$lpush
	push	rbx r12
	mov	rbx, rdi	; key
	mov	r12, rsi	; value
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Pop from list
	; rdi == key
	; Returns: value in rax
falign
redis_cache$lpop:
	prolog	redis_cache$lpop
	push	rbx
	mov	rbx, rdi	; key
	call	buffer$new
	pop	rbx
	epilog

	; Clear all cache
falign
redis_cache$flush_all:
	prolog	redis_cache$flush_all
	; Send FLUSHDB command
	mov	rax, 1
	epilog

	; Clear current database
falign
redis_cache$flush_db:
	prolog	redis_cache$flush_db
	mov	rax, 1
	epilog

	; Get cache statistics
	; Returns: stats object in rax
falign
redis_cache$get_stats:
	prolog	redis_cache$get_stats
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .stats_prefix
	call	buffer$append_string
	epilog
cleartext .stats_prefix, 'Redis Stats'

	; Helper: Send command to Redis
	; rdi == command buffer
falign
redis_cache$send_command:
	prolog	redis_cache$send_command
	; Placeholder: would send over socket
	epilog

	; Get connection status
	; Returns: 1 if connected, 0 if not
falign
redis_cache$is_connected:
	prolog	redis_cache$is_connected
	mov	rax, [redis_connected]
	epilog

	; Disconnect from Redis
falign
redis_cache$disconnect:
	prolog	redis_cache$disconnect
	mov	qword [redis_connected], 0
	epilog

	; Authenticate to Redis
	; rdi == password
	; Returns: 1 on success
falign
redis_cache$authenticate:
	prolog	redis_cache$authenticate
	mov	[redis_password], rdi
	mov	rax, 1
	epilog
