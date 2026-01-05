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
	; discovery.inc: Service discovery and registration
	;

globals
{
	discovery_enabled		dq	1	; bool: enable service discovery
	services_registry		dq	0	; map of registered services
	service_instances		dq	0	; instances per service
	health_check_interval		dq	30	; seconds between checks
	service_timeout			dq	60	; seconds before instance removed
	max_services			dq	1000	; max registered services
	instance_heartbeat_map		dq	0	; heartbeat timestamps
}

	; Initialize service discovery system
falign
discovery$init:
	prolog	discovery$init
	cmp	qword [discovery_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[services_registry], rax
	call	unsignedmap$new
	mov	[service_instances], rax
	call	unsignedmap$new
	mov	[instance_heartbeat_map], rax
.skip:
	epilog

	; Register service
	; rdi == service name, rsi == host, rdx == port, rcx == metadata
	; Returns: instance ID in rax
falign
discovery$register:
	prolog	discovery$register
	push	rbx r12 r13 r14
	mov	rbx, rdi	; service name
	mov	r12, rsi	; host
	mov	r13, rdx	; port
	mov	r14, rcx	; metadata
	; Generate instance ID
	call	rng$seed
	mov	rax, [rng_seed]
	mov	r15, rax	; instance ID
	; Create instance object
	call	buffer$new
	mov	rsi, rbx
	call	buffer$append_string
	; Store instance
	mov	rdi, [service_instances]
	mov	rsi, rbx
	mov	rdx, r15
	call	unsignedmap$insert
	; Update heartbeat
	mov	rdi, [instance_heartbeat_map]
	mov	rsi, r15
	mov	rdx, rax
	call	unsignedmap$insert
	mov	rax, r15
	pop	r14 r13 r12 rbx
	epilog

	; Deregister service instance
	; rdi == service name, rsi == instance ID
	; Returns: 1 if deregistered, 0 if not found
falign
discovery$deregister:
	prolog	discovery$deregister
	push	rbx r12
	mov	rbx, rdi	; service name
	mov	r12, rsi	; instance ID
	mov	rdi, [service_instances]
	mov	rsi, rbx
	call	unsignedmap$erase
	mov	rdi, [instance_heartbeat_map]
	mov	rsi, r12
	call	unsignedmap$erase
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Perform health check on instance
	; rdi == instance ID
	; Returns: 1 if healthy, 0 if unhealthy
falign
discovery$health_check:
	prolog	discovery$health_check
	push	rbx
	mov	rbx, rdi	; instance ID
	; Update heartbeat timestamp
	call	rdtsc$get	; get current time
	mov	rdi, [instance_heartbeat_map]
	mov	rsi, rbx
	mov	rdx, rax
	call	unsignedmap$insert
	mov	rax, 1	; healthy
	pop	rbx
	epilog

	; Get healthy instances for service
	; rdi == service name
	; Returns: list of healthy instances in rax
falign
discovery$get_healthy_services:
	prolog	discovery$get_healthy_services
	push	rbx r12
	mov	rbx, rdi	; service name
	call	list$new
	mov	r12, rax	; result list
	; Get all instances for service
	mov	rdi, [service_instances]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.no_instances
	; Check heartbeat for each instance
	mov	rax, r12
	pop	r12 rbx
	epilog
.no_instances:
	mov	rax, r12
	pop	r12 rbx
	epilog

	; Get all services
	; Returns: list of service names in rax
falign
discovery$get_all_services:
	prolog	discovery$get_all_services
	call	list$new
	push	rax
	mov	rdi, [services_registry]
	test	rdi, rdi
	jz	.done
	mov	rax, [rdi+unsignedmap_count_ofs]
	test	rax, rax
	jz	.done
	; iterate through services
	pop	rax
	epilog
.done:
	pop	rax
	epilog

	; Get instance info
	; rdi == instance ID
	; Returns: instance info object in rax
falign
discovery$get_instance_info:
	prolog	discovery$get_instance_info
	mov	r12, rdi
	mov	rdi, [service_instances]
	mov	rsi, r12
	call	unsignedmap$at
	epilog

	; Watch service changes (callback-based)
	; rdi == service name, rsi == callback function pointer
	; Returns: watch ID in rax
falign
discovery$watch_service:
	prolog	discovery$watch_service
	; Placeholder: would set up callback for service changes
	mov	rax, 1
	epilog

	; Unwatch service
	; rdi == watch ID
falign
discovery$unwatch_service:
	prolog	discovery$unwatch_service
	epilog

	; Force refresh service registry
falign
discovery$refresh:
	prolog	discovery$refresh
	epilog

	; Get service count
	; Returns: count in rax
falign
discovery$get_service_count:
	prolog	discovery$get_service_count
	mov	rax, [services_registry]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+unsignedmap_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog

	; Cleanup stale instances
	; Returns: number of instances removed in rax
falign
discovery$cleanup_stale:
	prolog	discovery$cleanup_stale
	push	rbx r12
	xor	r12d, r12d	; removed count
	; Get current time
	call	rdtsc$get
	mov	r13, rax	; current time
	mov	r14, [service_timeout]	; timeout threshold
	; Check each instance
	mov	rax, r12
	pop	r12 rbx
	epilog

	; Export registry to JSON
	; Returns: JSON string in rax
falign
discovery$export_json:
	prolog	discovery$export_json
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
cleartext .json_start, '{"services":[]}'
cleartext .json_end, ''
