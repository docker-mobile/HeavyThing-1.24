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
	; plugins.inc: Plugin system for extending rwasa
	;

globals
{
	plugins_enabled			dq	0	; bool: enable plugins
	loaded_plugins			dq	0	; list of loaded plugins
	plugin_registry			dq	0	; plugin metadata map
	plugin_hooks			dq	0	; registered hooks
	plugins_dir			dq	.default_plugins_dir
	plugin_init_timeout		dq	5000	; milliseconds
	max_plugins			dq	100
}

	; Initialize plugin system
falign
plugins$init:
	prolog	plugins$init
	cmp	qword [plugins_enabled], 0
	je	.skip
	call	list$new
	mov	[loaded_plugins], rax
	call	unsignedmap$new
	mov	[plugin_registry], rax
	call	unsignedmap$new
	mov	[plugin_hooks], rax
.skip:
	epilog

	; Load plugin from file
	; rdi == plugin name/path
	; Returns: 1 on success, 0 on failure
falign
plugins$load:
	prolog	plugins$load
	push	rbx r12 r13
	mov	rbx, rdi	; plugin path
	; check plugin count limit
	mov	rdi, [loaded_plugins]
	cmp	[rdi+list_count_ofs], [max_plugins]
	jge	.max_exceeded
	; validate plugin
	call	plugins$validate
	test	rax, rax
	jz	.invalid_plugin
	; load plugin (load as shared object/module)
	mov	rdi, rbx
	call	plugins$load_module
	test	rax, rax
	jz	.load_failed
	mov	r12, rax	; module handle
	; call plugin init function
	call	plugins$call_init
	test	rax, rax
	jz	.init_failed
	; register plugin
	mov	rdi, [loaded_plugins]
	mov	rsi, r12
	call	list$push_back
	mov	rax, 1
	pop	r13 r12 rbx
	epilog
.max_exceeded:
.invalid_plugin:
.load_failed:
.init_failed:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog

	; Unload plugin
	; rdi == plugin name
	; Returns: 1 on success, 0 on failure
falign
plugins$unload:
	prolog	plugins$unload
	push	rbx
	mov	rbx, rdi	; plugin name
	; find plugin in loaded list
	mov	rdi, [loaded_plugins]
	xor	rcx, rcx
.search_loop:
	cmp	rcx, [rdi+list_count_ofs]
	jge	.not_found
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.search_next
	; compare plugin name
	mov	r12, rax	; plugin module
	; call plugin cleanup
	mov	rdi, r12
	call	plugins$call_cleanup
	; remove from list
	mov	rdi, [loaded_plugins]
	mov	rsi, r12
	call	list$remove
	mov	rax, 1
	pop	rbx
	epilog
.search_next:
	inc	rcx
	jmp	.search_loop
.not_found:
	xor	eax, eax
	pop	rbx
	epilog

	; Register plugin hook
	; rdi == hook name, rsi == handler function
falign
plugins$register_hook:
	prolog	plugins$register_hook
	push	rbx r12
	mov	rbx, rdi	; hook name
	mov	r12, rsi	; handler function
	; get or create hook list
	mov	rdi, [plugin_hooks]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.hook_list_exists
	call	list$new
	mov	r13, rax	; new list
	mov	rdi, [plugin_hooks]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, r13
.hook_list_exists:
	; add handler to list
	mov	rdi, rax
	mov	rsi, r12
	call	list$push_back
	pop	r12 rbx
	epilog

	; Call plugin hook
	; rdi == hook name, rsi == hook arguments
	; Returns: hook result in rax
falign
plugins$call_hook:
	prolog	plugins$call_hook
	push	rbx r12 r13
	mov	rbx, rdi	; hook name
	mov	r12, rsi	; arguments
	; get hook handlers
	mov	rdi, [plugin_hooks]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.no_handlers
	mov	r13, rax	; handler list
	; call each handler
	xor	rcx, rcx
.handler_loop:
	cmp	rcx, [r13+list_count_ofs]
	jge	.handlers_done
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.handler_next
	mov	r14, rax	; handler function
	mov	rdi, r12	; arguments
	call	r14	; call handler
.handler_next:
	inc	rcx
	jmp	.handler_loop
.handlers_done:
	mov	rax, 1	; success
	pop	r13 r12 rbx
	epilog
.no_handlers:
	xor	eax, eax	; no handlers registered
	pop	r13 r12 rbx
	epilog

	; Get loaded plugins list
	; Returns: plugin list in rax
falign
plugins$get_loaded:
	prolog	plugins$get_loaded
	mov	rax, [loaded_plugins]
	epilog

	; Get plugin info
	; rdi == plugin name
	; Returns: plugin info map in rax
falign
plugins$get_info:
	prolog	plugins$get_info
	mov	rsi, rdi
	mov	rdi, [plugin_registry]
	call	unsignedmap$at
	epilog

	; Enable/disable plugin
	; rdi == plugin name, rsi == enable flag
falign
plugins$set_enabled:
	prolog	plugins$set_enabled
	push	rbx r12
	mov	rbx, rdi	; plugin name
	mov	r12, rsi	; enable flag
	; get plugin info
	mov	rdi, [plugin_registry]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.plugin_not_found
	mov	rdi, rax	; plugin info
	mov	rsi, .enabled_key
	mov	rdx, r12
	call	unsignedmap$insert
	pop	r12 rbx
	epilog
.plugin_not_found:
	pop	r12 rbx
	epilog
cleartext .enabled_key, 'enabled'

	; Validate plugin
	; rdi == plugin path
	; Returns: 1 if valid, 0 if invalid
falign
plugins$validate:
	prolog	plugins$validate
	; check if file exists
	; check if file has proper plugin header/magic
	mov	rax, 1	; assume valid for now
	epilog

	; Load plugin module
	; rdi == plugin path
	; Returns: module handle in rax
falign
plugins$load_module:
	prolog	plugins$load_module
	; placeholder: would load shared object/module
	; return dummy handle for now
	mov	rax, 0x1000
	epilog

	; Call plugin init function
	; rdi == module handle
	; Returns: 1 on success, 0 on failure
falign
plugins$call_init:
	prolog	plugins$call_init
	; call the init_plugin function in loaded module
	mov	rax, 1	; success
	epilog

	; Call plugin cleanup function
	; rdi == module handle
falign
plugins$call_cleanup:
	prolog	plugins$call_cleanup
	; call the cleanup_plugin function in module
	epilog

	; Get plugin count
	; Returns: count in rax
falign
plugins$get_count:
	prolog	plugins$get_count
	mov	rax, [loaded_plugins]
	cmp	rax, 0
	je	.zero_plugins
	mov	rax, [rax+list_count_ofs]
	epilog
.zero_plugins:
	xor	eax, eax
	epilog

	; Reload plugin
	; rdi == plugin name
	; Returns: 1 on success, 0 on failure
falign
plugins$reload:
	prolog	plugins$reload
	push	rbx
	mov	rbx, rdi	; plugin name
	; unload
	mov	rdi, rbx
	call	plugins$unload
	; load
	mov	rdi, rbx
	call	plugins$load
	pop	rbx
	epilog

	; Set plugin option
	; rdi == plugin name, rsi == option name, rdx == option value
falign
plugins$set_option:
	prolog	plugins$set_option
	push	rbx r12 r13
	mov	rbx, rdi	; plugin name
	mov	r12, rsi	; option name
	mov	r13, rdx	; option value
	; get plugin info
	mov	rdi, [plugin_registry]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.plugin_not_found
	; set option
	mov	rdi, rax
	mov	rsi, r12
	mov	rdx, r13
	call	unsignedmap$insert
	pop	r13 r12 rbx
	epilog
.plugin_not_found:
	pop	r13 r12 rbx
	epilog

	; Get plugin option
	; rdi == plugin name, rsi == option name
	; Returns: option value in rax
falign
plugins$get_option:
	prolog	plugins$get_option
	push	rbx r12
	mov	rbx, rdi	; plugin name
	mov	r12, rsi	; option name
	; get plugin info
	mov	rdi, [plugin_registry]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.plugin_not_found
	; get option
	mov	rdi, rax
	mov	rsi, r12
	call	unsignedmap$at
	pop	r12 rbx
	epilog
.plugin_not_found:
	xor	eax, eax
	pop	r12 rbx
	epilog

cleartext .default_plugins_dir, '/opt/rwasa/plugins'
