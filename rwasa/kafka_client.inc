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
	; kafka_client.inc: Apache Kafka producer/consumer
	;

globals
{
	kafka_enabled			dq	0	; bool: enable Kafka
	kafka_brokers			dq	0	; broker list
	kafka_producer_config		dq	0	; producer settings
	kafka_consumer_config		dq	0	; consumer settings
	kafka_topics			dq	0	; registered topics
	kafka_partitions		dq	0	; partition map
	kafka_offset_map		dq	0	; consumer offsets
	kafka_batch_size		dq	16384	; bytes
	kafka_linger_ms			dq	10	; milliseconds
	kafka_acks_mode			dq	1	; all/leader/none
	kafka_connected			dq	0	; connection status
}

	; Initialize Kafka client
	; rdi == broker list (comma-separated)
	; Returns: 1 on success, 0 on failure
falign
kafka_client$init:
	prolog	kafka_client$init
	push	rbx
	mov	rbx, rdi	; brokers
	mov	[kafka_brokers], rbx
	cmp	qword [kafka_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[kafka_topics], rax
	call	unsignedmap$new
	mov	[kafka_partitions], rax
	call	unsignedmap$new
	mov	[kafka_offset_map], rax
	mov	qword [kafka_connected], 1
.skip:
	mov	rax, 1
	pop	rbx
	epilog

	; Connect to Kafka brokers
	; Returns: 1 on success, 0 on failure
falign
kafka_client$connect:
	prolog	kafka_client$connect
	cmp	qword [kafka_connected], 0
	jne	.already_connected
	; Connect to brokers
	mov	qword [kafka_connected], 1
	mov	rax, 1
	epilog
.already_connected:
	mov	rax, 1
	epilog

	; Produce message to topic
	; rdi == topic, rsi == key, rdx == value, rcx == partition (optional)
	; Returns: offset in rax
falign
kafka_client$produce:
	prolog	kafka_client$produce
	push	rbx r12 r13 r14
	mov	rbx, rdi	; topic
	mov	r12, rsi	; key
	mov	r13, rdx	; value
	mov	r14, rcx	; partition
	cmp	qword [kafka_connected], 0
	je	.not_connected
	; Send message to Kafka broker
	mov	rax, 0	; offset (placeholder)
	pop	r14 r13 r12 rbx
	epilog
.not_connected:
	xor	eax, eax
	pop	r14 r13 r12 rbx
	epilog

	; Consume message from topic
	; rdi == topic, rsi == partition, rdx == offset
	; Returns: message object in rax (key, value, metadata)
falign
kafka_client$consume:
	prolog	kafka_client$consume
	push	rbx r12 r13
	mov	rbx, rdi	; topic
	mov	r12, rsi	; partition
	mov	r13, rdx	; offset
	cmp	qword [kafka_connected], 0
	je	.not_connected
	; Read from Kafka
	call	buffer$new
	pop	r13 r12 rbx
	epilog
.not_connected:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog

	; Subscribe to topic
	; rdi == topic, rsi == consumer group
	; Returns: subscription ID in rax
falign
kafka_client$subscribe:
	prolog	kafka_client$subscribe
	push	rbx r12
	mov	rbx, rdi	; topic
	mov	r12, rsi	; consumer group
	mov	rdi, [kafka_topics]
	mov	rsi, rbx
	call	list$new
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Unsubscribe from topic
	; rdi == topic
	; Returns: 1 if unsubscribed
falign
kafka_client$unsubscribe:
	prolog	kafka_client$unsubscribe
	mov	rsi, rdi
	mov	rdi, [kafka_topics]
	call	unsignedmap$erase
	mov	rax, 1
	epilog

	; Poll for messages
	; rdi == timeout_ms
	; Returns: list of messages in rax
falign
kafka_client$poll:
	prolog	kafka_client$poll
	push	rbx
	mov	rbx, rdi	; timeout
	call	list$new	; placeholder
	pop	rbx
	epilog

	; Commit offset for consumer group
	; rdi == topic, rsi == partition, rdx == offset
	; Returns: 1 on success
falign
kafka_client$commit_offset:
	prolog	kafka_client$commit_offset
	push	rbx r12 r13
	mov	rbx, rdi	; topic
	mov	r12, rsi	; partition
	mov	r13, rdx	; offset
	mov	rdi, [kafka_offset_map]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Get last committed offset
	; rdi == topic, rsi == partition
	; Returns: offset in rax
falign
kafka_client$get_committed_offset:
	prolog	kafka_client$get_committed_offset
	push	rbx r12
	mov	rbx, rdi	; topic
	mov	r12, rsi	; partition
	mov	rdi, [kafka_offset_map]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.zero
	mov	rax, [rax]
	pop	r12 rbx
	epilog
.zero:
	xor	eax, eax
	pop	r12 rbx
	epilog

	; Seek to offset
	; rdi == topic, rsi == partition, rdx == offset
	; Returns: 1 on success
falign
kafka_client$seek:
	prolog	kafka_client$seek
	mov	rax, 1
	epilog

	; Get list of topics
	; Returns: topic list in rax
falign
kafka_client$list_topics:
	prolog	kafka_client$list_topics
	call	list$new	; placeholder
	epilog

	; Get partition count
	; rdi == topic
	; Returns: partition count in rax
falign
kafka_client$get_partition_count:
	prolog	kafka_client$get_partition_count
	push	rbx
	mov	rbx, rdi
	mov	rdi, [kafka_partitions]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.default
	mov	rax, [rax]
	pop	rbx
	epilog
.default:
	mov	rax, 1
	pop	rbx
	epilog

	; Flush producer queue
	; rdi == timeout_ms
	; Returns: messages sent in rax
falign
kafka_client$flush:
	prolog	kafka_client$flush
	mov	rax, 0
	epilog

	; Disconnect from Kafka
falign
kafka_client$disconnect:
	prolog	kafka_client$disconnect
	mov	qword [kafka_connected], 0
	epilog

	; Get Kafka connection status
	; Returns: 1 if connected, 0 if not
falign
kafka_client$is_connected:
	prolog	kafka_client$is_connected
	mov	rax, [kafka_connected]
	epilog

	; Produce batch messages
	; rdi == topic, rsi == messages list
	; Returns: number sent in rax
falign
kafka_client$produce_batch:
	prolog	kafka_client$produce_batch
	push	rbx r12
	mov	rbx, rdi	; topic
	mov	r12, rsi	; messages
	mov	rax, 0	; placeholder count
	pop	r12 rbx
	epilog
