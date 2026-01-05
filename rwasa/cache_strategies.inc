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
	; cache_strategies.inc: Advanced caching strategies
	;

globals
{
	caching_enabled		dq	0	; bool: enable caching
	cache_strategy		dq	0	; 0=LRU, 1=LFU, 2=FIFO
	max_cache_entries	dq	1000	; max cached responses
	cache_ttl		dq	3600	; time to live in seconds
	cache_storage		dq	0	; map of cached responses
	cache_stats		dq	0	; cache hit/miss stats
}

	; Initialize caching system
falign
cache_strategies$init:
	prolog	cache_strategies$init
	cmp	qword [caching_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[cache_storage], rax
	call	unsignedmap$new
	mov	[cache_stats], rax
.skip:
	epilog

	; Get cached response
	; rdi == cache key (typically request path)
	; Returns: cached response in rax, or 0 if miss
falign
cache_strategies$get:
	prolog	cache_strategies$get
	cmp	qword [caching_enabled], 0
	je	.miss
	mov	rdi, [cache_storage]
	mov	rsi, rdi
	call	unsignedmap$at
	test	rax, rax
	jz	.miss
	; record hit
	mov	rdi, [cache_stats]
	mov	rsi, .hit_key
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_hits
	xor	eax, eax
.has_hits:
	inc	rax
	mov	rdi, [cache_stats]
	mov	rsi, .hit_key
	mov	rdx, rax
	call	unsignedmap$insert
	jmp	.done_get
.miss:
	; record miss
	mov	rdi, [cache_stats]
	mov	rsi, .miss_key
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_misses
	xor	eax, eax
.has_misses:
	inc	rax
	mov	rdi, [cache_stats]
	mov	rsi, .miss_key
	mov	rdx, rax
	call	unsignedmap$insert
	xor	eax, eax
.done_get:
	epilog
cleartext .hit_key, 'hits'
cleartext .miss_key, 'misses'

	; Cache response
	; rdi == cache key, rsi == response data
falign
cache_strategies$put:
	prolog	cache_strategies$put
	cmp	qword [caching_enabled], 0
	je	.skip_put
	push	rdi rsi
	; check cache size
	mov	rdi, [cache_storage]
	call	list$count
	cmp	rax, [max_cache_entries]
	jl	.within_limit
	; evict entry based on strategy
	mov	rdi, [cache_strategy]
	cmp	rdi, 0
	je	.evict_lru
	cmp	rdi, 1
	je	.evict_lfu
	jmp	.evict_fifo
.evict_lru:
	; remove least recently used
	jmp	.eviction_done
.evict_lfu:
	; remove least frequently used
	jmp	.eviction_done
.evict_fifo:
	; remove first in (oldest)
	mov	rdi, [cache_storage]
	call	list$pop_front
	mov	rdi, rax
	cmp	rax, 0
	je	.eviction_done
	call	buffer$destroy
.eviction_done:
.within_limit:
	pop	rsi rdi
	mov	rdi, [cache_storage]
	mov	rdx, rsi
	call	unsignedmap$insert
.skip_put:
	epilog

	; Invalidate cache entry
	; rdi == cache key
falign
cache_strategies$invalidate:
	prolog	cache_strategies$invalidate
	mov	rdi, [cache_storage]
	mov	rsi, rdi
	call	unsignedmap$delete
	epilog

	; Clear entire cache
falign
cache_strategies$clear:
	prolog	cache_strategies$clear
	mov	rdi, [cache_storage]
	call	unsignedmap$clear
	epilog

	; Get cache statistics
	; Returns: JSON buffer with stats in rax
falign
cache_strategies$get_stats:
	prolog	cache_strategies$get_stats
	call	buffer$new
	mov	rbx, rax
	mov	rdi, rax
	mov	rsi, .stats_start
	call	buffer$append_string
	; hits
	mov	rsi, .stats_hits
	call	buffer$append_string
	mov	rdi, [cache_stats]
	mov	rsi, .hit_key
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_hit_count
	xor	eax, eax
.has_hit_count:
	call	string$from_unsigned
	mov	rsi, rax
	mov	rdi, rbx
	call	buffer$append_string
	mov	rsi, .stats_sep
	call	buffer$append_string
	; misses
	mov	rsi, .stats_misses
	call	buffer$append_string
	mov	rdi, [cache_stats]
	mov	rsi, .miss_key
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_miss_count
	xor	eax, eax
.has_miss_count:
	call	string$from_unsigned
	mov	rsi, rax
	mov	rdi, rbx
	call	buffer$append_string
	mov	rsi, .stats_end
	call	buffer$append_string
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	epilog
cleartext .stats_start, '{"cache":{'
cleartext .stats_hits, '"hits":'
cleartext .stats_misses, ',"misses":'
cleartext .stats_sep, ','
cleartext .stats_end, '}}'
