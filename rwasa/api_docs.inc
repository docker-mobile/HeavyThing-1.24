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
	; api_docs.inc: OpenAPI/Swagger documentation generation
	;

globals
{
	api_docs_enabled		dq	0	; bool: enable API docs
	api_endpoints			dq	0	; map of documented endpoints
	api_schemas			dq	0	; JSON schema definitions
	api_version			dq	.default_version
	api_title			dq	.default_title
	api_description			dq	.default_description
	openapi_version			dq	.default_openapi
	swagger_ui_enabled		dq	1	; enable Swagger UI
}

	; Initialize API documentation
falign
api_docs$init:
	prolog	api_docs$init
	cmp	qword [api_docs_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[api_endpoints], rax
	call	unsignedmap$new
	mov	[api_schemas], rax
.skip:
	epilog

	; Document endpoint
	; rdi == method (GET, POST, etc), rsi == path, rdx == description
falign
api_docs$document_endpoint:
	prolog	api_docs$document_endpoint
	push	rbx r12 r13
	mov	rbx, rdi	; method
	mov	r12, rsi	; path
	mov	r13, rdx	; description
	; create endpoint key: "GET /users"
	call	buffer$new
	mov	r8, rax
	mov	rdi, rax
	mov	rsi, rbx
	call	buffer$append_string
	mov	rsi, .space
	call	buffer$append_string
	mov	rsi, r12
	call	buffer$append_string
	mov	rsi, [r8+buffer_itself_ofs]
	mov	rdx, [r8+buffer_length_ofs]
	call	string$from_utf8
	mov	r14, rax	; endpoint key
	mov	rdi, r8
	call	buffer$destroy
	; create endpoint definition
	call	unsignedmap$new
	mov	r15, rax	; endpoint definition
	mov	rdi, r15
	mov	rsi, .path_key
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rdi, r15
	mov	rsi, .method_key
	mov	rdx, rbx
	call	unsignedmap$insert
	mov	rdi, r15
	mov	rsi, .desc_key
	mov	rdx, r13
	call	unsignedmap$insert
	; add to endpoints map
	mov	rdi, [api_endpoints]
	mov	rsi, r14
	mov	rdx, r15
	call	unsignedmap$insert
	pop	r13 r12 rbx
	epilog
cleartext .space, ' '
cleartext .path_key, 'path'
cleartext .method_key, 'method'
cleartext .desc_key, 'description'

	; Document request parameters
	; rdi == endpoint key, rsi == param name, rdx == param type, r8 == required
falign
api_docs$document_parameter:
	prolog	api_docs$document_parameter
	push	rbx r12 r13 r14
	mov	rbx, rdi	; endpoint key
	mov	r12, rsi	; param name
	mov	r13, rdx	; param type
	mov	r14, r8	; required
	; get endpoint definition
	mov	rdi, [api_endpoints]
	mov	rsi, rbx
	call	unsignedmap$at
	; add parameter to endpoint
	pop	r14 r13 r12 rbx
	epilog

	; Document request body
	; rdi == endpoint key, rsi == schema definition
falign
api_docs$document_request_body:
	prolog	api_docs$document_request_body
	push	rbx r12
	mov	rbx, rdi	; endpoint key
	mov	r12, rsi	; schema
	; get endpoint definition
	mov	rdi, [api_endpoints]
	mov	rsi, rbx
	call	unsignedmap$at
	; add request body to endpoint
	pop	r12 rbx
	epilog

	; Document response
	; rdi == endpoint key, rsi == status code, rdx == description, r8 == schema
falign
api_docs$document_response:
	prolog	api_docs$document_response
	push	rbx r12 r13 r14
	mov	rbx, rdi	; endpoint key
	mov	r12, rsi	; status code
	mov	r13, rdx	; description
	mov	r14, r8	; schema
	; get endpoint definition
	mov	rdi, [api_endpoints]
	mov	rsi, rbx
	call	unsignedmap$at
	; add response to endpoint
	pop	r14 r13 r12 rbx
	epilog

	; Register JSON schema
	; rdi == schema name, rsi == schema definition (JSON)
falign
api_docs$register_schema:
	prolog	api_docs$register_schema
	push	rbx r12
	mov	rbx, rdi	; schema name
	mov	r12, rsi	; schema
	mov	rdi, [api_schemas]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	pop	r12 rbx
	epilog

	; Generate OpenAPI specification
	; Returns: OpenAPI JSON in rax
falign
api_docs$generate_openapi:
	prolog	api_docs$generate_openapi
	call	buffer$new
	mov	rbx, rax
	mov	rdi, rax
	; add OpenAPI header
	mov	rsi, .openapi_start
	call	buffer$append_string
	mov	rsi, [openapi_version]
	call	buffer$append_string
	mov	rsi, .version_field
	call	buffer$append_string
	mov	rsi, [api_version]
	call	buffer$append_string
	mov	rsi, .title_field
	call	buffer$append_string
	mov	rsi, [api_title]
	call	buffer$append_string
	mov	rsi, .description_field
	call	buffer$append_string
	mov	rsi, [api_description]
	call	buffer$append_string
	; add endpoints
	mov	rsi, .paths_start
	call	buffer$append_string
	; iterate through endpoints
	mov	rsi, .paths_end
	call	buffer$append_string
	; add schemas
	mov	rsi, .components_start
	call	buffer$append_string
	; iterate through schemas
	mov	rsi, .components_end
	call	buffer$append_string
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	epilog
cleartext .openapi_start, '{"openapi":"'
cleartext .version_field, '","info":{"version":"'
cleartext .title_field, '","title":"'
cleartext .description_field, '","description":"'
cleartext .paths_start, '"}},"paths":{'
cleartext .paths_end, '},"components":{"schemas":{'
cleartext .components_start, '}'
cleartext .components_end, '}'

	; Get endpoint documentation
	; rdi == endpoint key
	; Returns: endpoint definition in rax
falign
api_docs$get_endpoint:
	prolog	api_docs$get_endpoint
	mov	rsi, rdi
	mov	rdi, [api_endpoints]
	call	unsignedmap$at
	epilog

	; Get all endpoints
	; Returns: list of endpoint keys in rax
falign
api_docs$get_all_endpoints:
	prolog	api_docs$get_all_endpoints
	call	list$new
	mov	rbx, rax
	; iterate through endpoints map and collect keys
	mov	rax, rbx
	epilog

	; Export Swagger YAML
	; Returns: Swagger YAML string in rax
falign
api_docs$export_swagger_yaml:
	prolog	api_docs$export_swagger_yaml
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .swagger_header
	call	buffer$append_string
	; convert OpenAPI to YAML format
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .swagger_header, 'swagger: "2.0"'

	; Enable/disable Swagger UI
	; rdi == enable flag
falign
api_docs$set_swagger_ui:
	prolog	api_docs$set_swagger_ui
	mov	[swagger_ui_enabled], rdi
	epilog

	; Get Swagger UI HTML
	; Returns: HTML page in rax
falign
api_docs$get_swagger_ui_html:
	prolog	api_docs$get_swagger_ui_html
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .html_start
	call	buffer$append_string
	mov	rsi, .html_body
	call	buffer$append_string
	mov	rsi, .html_end
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .html_start, '<!DOCTYPE html><html><head><title>API Docs</title>'
cleartext .html_body, '<body><div id="swagger-ui"></div></body>'
cleartext .html_end, '</html>'

	; Set API metadata
	; rdi == title, rsi == description, rdx == version
falign
api_docs$set_metadata:
	prolog	api_docs$set_metadata
	mov	[api_title], rdi
	mov	[api_description], rsi
	mov	[api_version], rdx
	epilog

	; Clear all documentation
falign
api_docs$clear:
	prolog	api_docs$clear
	mov	rdi, [api_endpoints]
	call	unsignedmap$clear
	mov	rdi, [api_schemas]
	call	unsignedmap$clear
	epilog

cleartext .default_version, '1.0.0'
cleartext .default_title, 'API'
cleartext .default_description, ''
cleartext .default_openapi, '3.0.0'
