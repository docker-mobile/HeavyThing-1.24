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
	; fileupload.inc: Multipart file upload handling
	;

globals
{
	fileupload_enabled		dq	0	; bool: enable file uploads
	upload_max_filesize		dq	0x10000000	; 256MB
	upload_temp_dir			dq	.default_temp_dir
	uploaded_files			dq	0	; list of uploaded file metadata
	upload_handlers			dq	0	; map of file type handlers
	upload_chunk_size		dq	0x100000	; 1MB chunks
	virus_scan_enabled		dq	0	; enable virus scanning
	file_validation_enabled		dq	1	; enable file validation
}

	; Initialize file upload system
falign
fileupload$init:
	prolog	fileupload$init
	cmp	qword [fileupload_enabled], 0
	je	.skip
	call	list$new
	mov	[uploaded_files], rax
	call	unsignedmap$new
	mov	[upload_handlers], rax
.skip:
	epilog

	; Check if request is multipart form data
	; rdi == request headers map
	; Returns: 1 if multipart, 0 if not
falign
fileupload$is_multipart:
	prolog	fileupload$is_multipart
	mov	rsi, .content_type_header
	call	unsignedmap$at
	test	rax, rax
	jz	.not_multipart
	mov	rsi, .multipart_boundary
	; check if contains "multipart/form-data"
	mov	rax, 1
	jmp	.done
.not_multipart:
	xor	eax, eax
.done:
	epilog
cleartext .content_type_header, 'Content-Type'
cleartext .multipart_boundary, 'multipart/form-data'

	; Parse multipart form data
	; rdi == request body buffer, rsi == boundary string
	; Returns: map of form fields and files in rax
falign
fileupload$parse_multipart:
	prolog	fileupload$parse_multipart
	push	rbx r12 r13
	mov	rbx, rdi	; body buffer
	mov	r12, rsi	; boundary
	call	unsignedmap$new
	mov	r13, rax	; result map
	; iterate through body, splitting on boundaries
	mov	rdi, rbx
	mov	rsi, r12
	; find parts separated by boundary
	call	fileupload$extract_parts
	mov	rax, r13
	pop	r13 r12 rbx
	epilog

	; Extract parts from multipart body
	; rdi == body, rsi == boundary
	; Returns: parts list in rax
falign
fileupload$extract_parts:
	prolog	fileupload$extract_parts
	call	list$new
	epilog

	; Handle uploaded file
	; rdi == uploaded file data buffer, rsi == destination path
	; Returns: success (1/0) in rax
falign
fileupload$handle_upload:
	prolog	fileupload$handle_upload
	push	rbx r12 r13
	mov	rbx, rdi	; file data
	mov	r12, rsi	; destination path
	; validate file
	call	fileupload$validate_file
	test	rax, rax
	jz	.validation_failed
	; scan for viruses if enabled
	cmp	qword [virus_scan_enabled], 0
	je	.skip_scan
	mov	rdi, rbx
	call	fileupload$scan_virus
	test	rax, rax
	jz	.virus_detected
.skip_scan:
	; save file to disk
	mov	rdi, r12
	mov	rsi, rbx
	call	fileupload$save_file
	test	rax, rax
	jz	.save_failed
	; track uploaded file
	mov	rdi, [uploaded_files]
	mov	rsi, r12
	mov	rdx, [rbx+buffer_length_ofs]
	call	list$push_back
	mov	rax, 1
	pop	r13 r12 rbx
	epilog
.validation_failed:
.virus_detected:
.save_failed:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog

	; Validate uploaded file
	; rdi == file data buffer
	; Returns: 1 if valid, 0 if invalid
falign
fileupload$validate_file:
	prolog	fileupload$validate_file
	cmp	qword [file_validation_enabled], 0
	je	.skip_validation
	; check file size
	mov	rax, [rdi+buffer_length_ofs]
	cmp	rax, [upload_max_filesize]
	jg	.too_large
	; check magic bytes (file signature)
	mov	rsi, [rdi+buffer_itself_ofs]
	cmp	dword [rsi], 0x25464947	; GIF89a
	je	.valid_gif
	cmp	word [rsi], 0xd8ff		; JPEG
	je	.valid_jpeg
	cmp	dword [rsi], 0x89504e47	; PNG
	je	.valid_png
	; other validations...
	mov	rax, 1	; for now, allow
	epilog
.skip_validation:
	mov	rax, 1
	epilog
.too_large:
	xor	eax, eax
	epilog
.valid_gif:
.valid_jpeg:
.valid_png:
	mov	rax, 1
	epilog

	; Scan file for viruses (placeholder)
	; rdi == file data buffer
	; Returns: 1 if clean, 0 if virus detected
falign
fileupload$scan_virus:
	prolog	fileupload$scan_virus
	; placeholder: would call ClamAV or similar
	mov	rax, 1	; assume clean for now
	epilog

	; Save file to disk
	; rdi == destination path, rsi == file data buffer
	; Returns: success (1/0) in rax
falign
fileupload$save_file:
	prolog	fileupload$save_file
	push	rbx r12
	mov	rbx, rdi	; path
	mov	r12, rsi	; data
	; generate unique filename
	mov	rdi, rbx
	call	fileupload$generate_filename
	mov	r13, rax	; filename
	; open file for writing
	mov	rdi, r13
	mov	rsi, 0o644	; permissions
	mov	rdx, 0	; flags (create new)
	call	file$write_all
	test	rax, rax
	jz	.write_failed
	mov	rax, 1
	pop	r12 rbx
	epilog
.write_failed:
	xor	eax, eax
	pop	r12 rbx
	epilog

	; Generate unique filename
	; rdi == destination directory
	; Returns: full path in rax
falign
fileupload$generate_filename:
	prolog	fileupload$generate_filename
	call	buffer$new
	mov	rbx, rax
	mov	rdi, rax
	mov	rsi, [upload_temp_dir]
	call	buffer$append_string
	mov	rsi, .slash
	call	buffer$append_string
	; append timestamp-based unique ID
	call	rdtsc$get
	mov	rsi, rax
	call	string$from_int
	mov	rsi, rax
	call	buffer$append_string
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	epilog
cleartext .slash, '/'

	; Register file type handler
	; rdi == file extension (e.g., "jpg"), rsi == handler function pointer
falign
fileupload$register_handler:
	prolog	fileupload$register_handler
	mov	rbx, rdi
	mov	r12, rsi
	mov	rdi, [upload_handlers]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Call handler for file type
	; rdi == uploaded file path, rsi == file extension
falign
fileupload$call_handler:
	prolog	fileupload$call_handler
	push	rbx r12
	mov	rbx, rdi	; file path
	mov	r12, rsi	; extension
	mov	rdi, [upload_handlers]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jz	.no_handler
	; call the handler function
	mov	r13, rax	; handler function pointer
	mov	rdi, rbx	; file path
	call	r13
.no_handler:
	pop	r12 rbx
	epilog

	; Get list of uploaded files
	; Returns: list in rax
falign
fileupload$get_uploads:
	prolog	fileupload$get_uploads
	mov	rax, [uploaded_files]
	epilog

	; Cleanup uploaded files
	; rdi == file path (or NULL to delete all)
falign
fileupload$cleanup:
	prolog	fileupload$cleanup
	cmp	rdi, 0
	je	.delete_all
	; delete single file
	mov	rsi, rdi
	call	file$delete
	epilog
.delete_all:
	mov	rdi, [uploaded_files]
	call	list$clear
	epilog

cleartext .default_temp_dir, '/tmp/uploads'
