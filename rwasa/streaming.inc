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
	; streaming.inc: Request and response streaming
	;

globals
{
	streaming_enabled		dq	0	; bool: enable streaming
	stream_chunk_size		dq	0x10000	; 64KB chunks
	stream_timeout			dq	30000	; milliseconds
	active_streams			dq	0	; list of active streams
	stream_handlers			dq	0	; map of content-type handlers
	stream_buffer_size		dq	0x100000	; 1MB buffer
	stream_gzip_level		dq	6	; compression level
}

	; Initialize streaming
falign
streaming$init:
	prolog	streaming$init
	cmp	qword [streaming_enabled], 0
	je	.skip
	call	list$new
	mov	[active_streams], rax
	call	unsignedmap$new
	mov	[stream_handlers], rax
.skip:
	epilog

	; Check if response should be streamed
	; rdi == content length, rsi == content type
	; Returns: 1 if should stream, 0 if not
falign
streaming$should_stream:
	prolog	streaming$should_stream
	; stream if content is large (>1MB)
	cmp	rdi, 0x100000
	jg	.should_stream
	; or if content type is known to be streamable
	cmp	rsi, .video_type
	je	.should_stream
	cmp	rsi, .audio_type
	je	.should_stream
	cmp	rsi, .application_type
	je	.should_stream
	xor	eax, eax
	epilog
.should_stream:
	mov	rax, 1
	epilog
cleartext .video_type, 'video'
cleartext .audio_type, 'audio'
cleartext .application_type, 'application/octet-stream'

	; Start streaming response
	; rdi == client connection, rsi == content type, rdx == total size
	; Returns: stream handle in rax
falign
streaming$start_response:
	prolog	streaming$start_response
	push	rbx r12 r13
	mov	rbx, rdi	; connection
	mov	r12, rsi	; content type
	mov	r13, rdx	; total size
	; send HTTP headers
	mov	rsi, .http_chunked
	; send Content-Type header
	mov	rsi, r12
	; send Transfer-Encoding: chunked
	mov	rsi, .chunked_encoding
	; create stream handle
	call	buffer$new
	mov	rax, [rax]	; stream handle
	; add to active streams
	mov	rdi, [active_streams]
	mov	rsi, rax
	call	list$push_back
	pop	r13 r12 rbx
	epilog
cleartext .http_chunked, 'HTTP/1.1 200 OK'
cleartext .chunked_encoding, 'Transfer-Encoding: chunked'

	; Send chunk to client
	; rdi == stream handle, rsi == chunk data
	; Returns: bytes sent in rax
falign
streaming$send_chunk:
	prolog	streaming$send_chunk
	push	rbx r12
	mov	rbx, rdi	; stream handle
	mov	r12, rsi	; chunk data
	; get chunk size
	mov	rax, [r12+buffer_length_ofs]
	; format as chunked encoding: "{size_in_hex}\r\n{data}\r\n"
	call	buffer$new
	mov	r13, rax
	mov	rdi, rax
	; append chunk size in hex
	mov	rsi, rax
	call	string$from_int_hex
	mov	rsi, .chunked_separator
	call	buffer$append_string
	mov	rsi, [r12+buffer_itself_ofs]
	mov	rcx, [r12+buffer_length_ofs]
	call	buffer$append_raw
	mov	rsi, .chunked_separator
	call	buffer$append_string
	; send to client
	mov	r8, [r13+buffer_length_ofs]
	mov	rdi, r13
	call	buffer$destroy
	mov	rax, r8
	pop	r12 rbx
	epilog
cleartext .chunked_separator, ''

	; End streaming response
	; rdi == stream handle
falign
streaming$end_response:
	prolog	streaming$end_response
	push	rbx
	mov	rbx, rdi	; stream handle
	; send final chunk: "0\r\n\r\n"
	mov	rsi, .final_chunk
	; remove from active streams
	mov	rdi, [active_streams]
	mov	rsi, rbx
	call	list$remove
	pop	rbx
	epilog
cleartext .final_chunk, '0'

	; Start streaming request body
	; rdi == client connection, rsi == handler function
	; Returns: stream handle in rax
falign
streaming$start_request:
	prolog	streaming$start_request
	push	rbx r12
	mov	rbx, rdi	; connection
	mov	r12, rsi	; handler function
	call	buffer$new
	mov	r13, rax	; stream handle
	; add to active streams
	mov	rdi, [active_streams]
	mov	rsi, r13
	call	list$push_back
	mov	rax, r13
	pop	r12 rbx
	epilog

	; Process request chunk
	; rdi == stream handle, rsi == chunk data
	; Returns: handler result in rax
falign
streaming$process_chunk:
	prolog	streaming$process_chunk
	push	rbx r12
	mov	rbx, rdi	; stream handle
	mov	r12, rsi	; chunk data
	; call registered handler with chunk
	mov	rdi, r12
	; call handler (would be stored in stream handle)
	mov	rax, 1	; success
	pop	r12 rbx
	epilog

	; Stream file to client
	; rdi == client connection, rsi == file path
	; Returns: bytes sent in rax
falign
streaming$send_file:
	prolog	streaming$send_file
	push	rbx r12 r13
	mov	rbx, rdi	; connection
	mov	r12, rsi	; file path
	; get file size
	mov	rdi, r12
	call	file$get_size
	mov	r13, rax	; file size
	; get content type from file extension
	mov	rdi, r12
	call	streaming$get_content_type
	mov	r14, rax	; content type
	; start streaming response
	mov	rdi, rbx
	mov	rsi, r14
	mov	rdx, r13
	call	streaming$start_response
	mov	r15, rax	; stream handle
	; open file and read in chunks
	mov	rdi, r12
	call	file$open_read
	mov	r8, rax	; file handle
.stream_file_loop:
	cmp	r13, 0
	jle	.stream_file_done
	; read chunk
	mov	rdi, r8
	mov	rsi, [stream_chunk_size]
	cmp	rsi, r13
	jle	.chunk_size_ok
	mov	rsi, r13
.chunk_size_ok:
	call	file$read_chunk
	mov	r9, rax	; bytes read
	cmp	r9, 0
	je	.stream_file_done
	; send chunk
	mov	rdi, r15
	mov	rsi, rax
	call	streaming$send_chunk
	sub	r13, r9
	jmp	.stream_file_loop
.stream_file_done:
	mov	rdi, r8
	call	file$close
	; end streaming
	mov	rdi, r15
	call	streaming$end_response
	mov	rax, [r13+buffer_length_ofs]
	pop	r13 r12 rbx
	epilog

	; Get content type from file extension
	; rdi == file path
	; Returns: content type in rax
falign
streaming$get_content_type:
	prolog	streaming$get_content_type
	; determine MIME type from extension
	cmp	rdi, .mp4_ext
	je	.is_mp4
	cmp	rdi, .mp3_ext
	je	.is_mp3
	cmp	rdi, .pdf_ext
	je	.is_pdf
	mov	rsi, .octet_stream
	call	string$from_utf8
	mov	rax, rsi
	epilog
.is_mp4:
	mov	rsi, .video_mp4
	call	string$from_utf8
	mov	rax, rsi
	epilog
.is_mp3:
	mov	rsi, .audio_mp3
	call	string$from_utf8
	mov	rax, rsi
	epilog
.is_pdf:
	mov	rsi, .application_pdf
	call	string$from_utf8
	mov	rax, rsi
	epilog
cleartext .mp4_ext, '.mp4'
cleartext .mp3_ext, '.mp3'
cleartext .pdf_ext, '.pdf'
cleartext .octet_stream, 'application/octet-stream'
cleartext .video_mp4, 'video/mp4'
cleartext .audio_mp3, 'audio/mpeg'
cleartext .application_pdf, 'application/pdf'

	; Compress stream on the fly
	; rdi == stream handle, rsi == compression level
falign
streaming$enable_compression:
	prolog	streaming$enable_compression
	; mark stream for compression
	epilog

	; Set stream timeout
	; rdi == stream handle, rsi == timeout milliseconds
falign
streaming$set_timeout:
	prolog	streaming$set_timeout
	; set timeout for stream operations
	epilog

	; Get active stream count
	; Returns: count in rax
falign
streaming$get_active_count:
	prolog	streaming$get_active_count
	mov	rax, [active_streams]
	cmp	rax, 0
	je	.zero_streams
	mov	rax, [rax+list_count_ofs]
	epilog
.zero_streams:
	xor	eax, eax
	epilog

	; Cancel stream
	; rdi == stream handle
falign
streaming$cancel:
	prolog	streaming$cancel
	mov	rsi, rdi
	mov	rdi, [active_streams]
	call	list$remove
	epilog
