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
	; image_processing.inc: Image processing and manipulation
	;

globals
{
	img_processing_enabled		dq	0	; bool: enable image processing
	img_cache_enabled		dq	1	; cache processed images
	img_cache_dir			dq	.default_cache_dir
	img_max_width			dq	4096
	img_max_height			dq	4096
	img_quality			dq	85	; JPEG quality
	img_processors			dq	0	; map of processors
	img_processing_queue		dq	0	; queue of pending jobs
}

	; Initialize image processing
falign
img$init:
	prolog	img$init
	cmp	qword [img_processing_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[img_processors], rax
	call	list$new
	mov	[img_processing_queue], rax
.skip:
	epilog

	; Resize image
	; rdi == input path, rsi == output path, rdx == width, r8 == height
	; Returns: success (1/0) in rax
falign
img$resize:
	prolog	img$resize
	push	rbx r12 r13 r14
	mov	rbx, rdi	; input
	mov	r12, rsi	; output
	mov	r13, rdx	; width
	mov	r14, r8	; height
	; validate dimensions
	cmp	r13, [img_max_width]
	jg	.invalid_dimensions
	cmp	r14, [img_max_height]
	jg	.invalid_dimensions
	; load image from input
	mov	rdi, rbx
	call	img$load
	mov	r15, rax	; image data
	test	rax, rax
	jz	.load_failed
	; perform resize (placeholder)
	mov	rdi, r15
	mov	rsi, r13
	mov	rdx, r14
	call	img$resize_internal
	; save to output
	mov	rdi, r12
	mov	rsi, r15
	call	img$save
	test	rax, rax
	jz	.save_failed
	mov	rax, 1
	pop	r14 r13 r12 rbx
	epilog
.invalid_dimensions:
.load_failed:
.save_failed:
	xor	eax, eax
	pop	r14 r13 r12 rbx
	epilog

	; Crop image
	; rdi == input path, rsi == output path, rdx == x, r8 == y, r9 == width, r10 == height
	; Returns: success (1/0) in rax
falign
img$crop:
	prolog	img$crop
	push	rbx r12 r13 r14 r15
	mov	rbx, rdi	; input
	mov	r12, rsi	; output
	mov	r13, rdx	; x
	mov	r14, r8	; y
	mov	r15, r9	; width
	push	r10		; height on stack
	mov	rdi, rbx
	call	img$load
	; perform crop
	pop	r10
	mov	rdi, rax	; image
	mov	rsi, r13	; x
	mov	rdx, r14	; y
	mov	rcx, r15	; width
	mov	r8, r10	; height
	call	img$crop_internal
	; save
	mov	rdi, r12
	mov	rsi, rax
	call	img$save
	test	rax, rax
	jnz	.crop_success
	xor	eax, eax
	pop	r15 r14 r13 r12 rbx
	epilog
.crop_success:
	mov	rax, 1
	pop	r15 r14 r13 r12 rbx
	epilog

	; Convert image format
	; rdi == input path, rsi == output path, rdx == output format
	; Returns: success (1/0) in rax
falign
img$convert:
	prolog	img$convert
	push	rbx r12 r13
	mov	rbx, rdi	; input
	mov	r12, rsi	; output
	mov	r13, rdx	; format
	mov	rdi, rbx
	call	img$load
	test	rax, rax
	jz	.convert_failed
	; convert to target format
	mov	rdi, rax	; image
	mov	rsi, r13	; format
	call	img$convert_internal
	; save
	mov	rdi, r12
	mov	rsi, rax
	call	img$save
	test	rax, rax
	jnz	.convert_success
	xor	eax, eax
	pop	r13 r12 rbx
	epilog
.convert_failed:
.convert_success:
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Apply filter
	; rdi == image data, rsi == filter type (grayscale, sepia, blur, etc)
	; Returns: filtered image in rax
falign
img$apply_filter:
	prolog	img$apply_filter
	push	rbx r12
	mov	rbx, rdi	; image
	mov	r12, rsi	; filter type
	; dispatch to specific filter
	cmp	r12, .filter_grayscale
	je	.do_grayscale
	cmp	r12, .filter_sepia
	je	.do_sepia
	cmp	r12, .filter_blur
	je	.do_blur
	mov	rax, rbx	; return unchanged
	pop	r12 rbx
	epilog
.do_grayscale:
	mov	rdi, rbx
	call	img$grayscale
	pop	r12 rbx
	epilog
.do_sepia:
	mov	rdi, rbx
	call	img$sepia
	pop	r12 rbx
	epilog
.do_blur:
	mov	rdi, rbx
	call	img$blur
	pop	r12 rbx
	epilog
cleartext .filter_grayscale, 'grayscale'
cleartext .filter_sepia, 'sepia'
cleartext .filter_blur, 'blur'

	; Generate thumbnail
	; rdi == input path, rsi == output path, rdx == thumb width, r8 == thumb height
	; Returns: success (1/0) in rax
falign
img$generate_thumbnail:
	prolog	img$generate_thumbnail
	push	rbx r12 r13 r14
	mov	rbx, rdi	; input
	mov	r12, rsi	; output
	mov	r13, rdx	; width
	mov	r14, r8	; height
	; check cache
	call	img$get_cache_path
	mov	r15, rax
	; load and resize
	mov	rdi, rbx
	mov	rsi, r15
	mov	rdx, r13
	mov	r8, r14
	call	img$resize
	pop	r14 r13 r12 rbx
	epilog

	; Load image from file
	; rdi == file path
	; Returns: image data handle in rax
falign
img$load:
	prolog	img$load
	push	rbx
	mov	rbx, rdi	; path
	; read file
	mov	rdi, rbx
	call	file$read_all
	; parse image format (JPEG, PNG, WebP, etc)
	mov	rbx, rax
	test	rax, rax
	jz	.load_failed
	mov	rax, rbx
	pop	rbx
	epilog
.load_failed:
	xor	eax, eax
	pop	rbx
	epilog

	; Save image to file
	; rdi == output path, rsi == image data
	; Returns: success (1/0) in rax
falign
img$save:
	prolog	img$save
	push	rbx r12
	mov	rbx, rdi	; path
	mov	r12, rsi	; image
	; encode image
	mov	rdi, r12
	call	img$encode
	; write to file
	mov	rdi, rbx
	mov	rsi, rax
	call	file$write_all
	test	rax, rax
	jnz	.save_success
	xor	eax, eax
	pop	r12 rbx
	epilog
.save_success:
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Get dimensions of image
	; rdi == image data
	; Returns: {width, height} in rax, rdx
falign
img$get_dimensions:
	prolog	img$get_dimensions
	; parse image header
	; return width in rax, height in rdx
	mov	rax, 1024	; placeholder
	mov	rdx, 768
	epilog

	; Get image info
	; rdi == file path
	; Returns: info map in rax
falign
img$get_info:
	prolog	img$get_info
	push	rbx
	mov	rbx, rdi	; path
	call	unsignedmap$new
	mov	r12, rax	; info map
	; load image
	mov	rdi, rbx
	call	img$load
	; get dimensions
	call	img$get_dimensions
	; store in map
	mov	rdi, r12
	mov	rsi, .width_key
	mov	rdx, rax
	call	unsignedmap$insert
	mov	rdi, r12
	mov	rsi, .height_key
	mov	rdx, rdx
	call	unsignedmap$insert
	mov	rax, r12
	pop	rbx
	epilog
cleartext .width_key, 'width'
cleartext .height_key, 'height'

	; Register image processor
	; rdi == format type, rsi == processor function
falign
img$register_processor:
	prolog	img$register_processor
	mov	rbx, rdi
	mov	r12, rsi
	mov	rdi, [img_processors]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Internal: resize
falign
img$resize_internal:
	prolog	img$resize_internal
	; placeholder: actual resize logic
	mov	rax, rdi
	epilog

	; Internal: crop
falign
img$crop_internal:
	prolog	img$crop_internal
	mov	rax, rdi
	epilog

	; Internal: convert
falign
img$convert_internal:
	prolog	img$convert_internal
	mov	rax, rdi
	epilog

	; Grayscale filter
falign
img$grayscale:
	prolog	img$grayscale
	mov	rax, rdi
	epilog

	; Sepia filter
falign
img$sepia:
	prolog	img$sepia
	mov	rax, rdi
	epilog

	; Blur filter
falign
img$blur:
	prolog	img$blur
	mov	rax, rdi
	epilog

	; Encode image
falign
img$encode:
	prolog	img$encode
	mov	rax, rdi
	epilog

	; Get cache path for processed image
falign
img$get_cache_path:
	prolog	img$get_cache_path
	call	buffer$new
	mov	rdi, rax
	mov	rsi, [img_cache_dir]
	call	buffer$append_string
	mov	rsi, .slash
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .slash, '/'
cleartext .default_cache_dir, '/tmp/img_cache'
