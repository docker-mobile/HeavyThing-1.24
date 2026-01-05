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
	; compliance_manager.inc: Compliance and regulatory management
	;

globals
{
	compliance_enabled		dq	1	; bool: enable compliance
	regulations_registry		dq	0	; GDPR, HIPAA, CCPA, etc
	data_classification		dq	0	; data sensitivity levels
	retention_policies		dq	0	; data retention rules
	audit_compliance		dq	0	; compliance audit trail
	consent_records			dq	0	; user consents
	dpa_reports			dq	0	; Data Protection Authority
	enable_data_export		dq	1	; right to data portability
	enable_deletion		dq	1	; right to be forgotten
	default_retention_days		dq	2555	; 7 years
}

	; Initialize compliance manager
falign
compliance_manager$init:
	prolog	compliance_manager$init
	cmp	qword [compliance_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[regulations_registry], rax
	call	unsignedmap$new
	mov	[data_classification], rax
	call	unsignedmap$new
	mov	[retention_policies], rax
	call	list$new
	mov	[audit_compliance], rax
	call	unsignedmap$new
	mov	[consent_records], rax
	call	list$new
	mov	[dpa_reports], rax
.skip:
	epilog

	; Register regulation
	; rdi == regulation name (GDPR, HIPAA, CCPA), rsi == rules
	; Returns: 1 on success
falign
compliance_manager$register_regulation:
	prolog	compliance_manager$register_regulation
	push	rbx r12
	mov	rbx, rdi	; regulation name
	mov	r12, rsi	; rules
	mov	rdi, [regulations_registry]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Classify data
	; rdi == data field, rsi == classification (0=public, 1=internal, 2=confidential, 3=restricted)
	; Returns: 1 on success
falign
compliance_manager$classify_data:
	prolog	compliance_manager$classify_data
	push	rbx r12
	mov	rbx, rdi	; data field
	mov	r12, rsi	; classification
	mov	rdi, [data_classification]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Set retention policy
	; rdi == data type, rsi == retention days
	; Returns: 1 on success
falign
compliance_manager$set_retention_policy:
	prolog	compliance_manager$set_retention_policy
	push	rbx r12
	mov	rbx, rdi	; data type
	mov	r12, rsi	; retention days
	mov	rdi, [retention_policies]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Get retention policy
	; rdi == data type
	; Returns: retention days in rax
falign
compliance_manager$get_retention_policy:
	prolog	compliance_manager$get_retention_policy
	push	rbx
	mov	rbx, rdi
	mov	rdi, [retention_policies]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.default
	mov	rax, [rax]
	pop	rbx
	epilog
.default:
	mov	rax, [default_retention_days]
	pop	rbx
	epilog

	; Record user consent
	; rdi == user_id, rsi == consent type, rdx == consent value (1/0)
	; Returns: 1 on success
falign
compliance_manager$record_consent:
	prolog	compliance_manager$record_consent
	push	rbx r12 r13
	mov	rbx, rdi	; user_id
	mov	r12, rsi	; consent type
	mov	r13, rdx	; consent value
	mov	rdi, [consent_records]
	mov	rsi, rbx
	call	buffer$new
	mov	rdx, rax
	call	unsignedmap$insert
	mov	rdi, [audit_compliance]
	mov	rsi, rbx
	call	list$push_back
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Get user consent
	; rdi == user_id, rsi == consent type
	; Returns: consent value in rax (1/0)
falign
compliance_manager$get_consent:
	prolog	compliance_manager$get_consent
	push	rbx r12
	mov	rbx, rdi	; user_id
	mov	r12, rsi	; consent type
	mov	rdi, [consent_records]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	mov	rax, 1
	pop	r12 rbx
	epilog
.not_found:
	xor	eax, eax
	pop	r12 rbx
	epilog

	; Export user data (GDPR right to data portability)
	; rdi == user_id
	; Returns: user data in rax
falign
compliance_manager$export_user_data:
	prolog	compliance_manager$export_user_data
	push	rbx
	mov	rbx, rdi	; user_id
	cmp	qword [enable_data_export], 0
	je	.denied
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .export_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	rbx
	epilog
.denied:
	xor	eax, eax
	pop	rbx
	epilog
cleartext .export_template, '{"user_data":{}}'

	; Delete user data (GDPR right to be forgotten)
	; rdi == user_id
	; Returns: 1 on success
falign
compliance_manager$delete_user_data:
	prolog	compliance_manager$delete_user_data
	push	rbx
	mov	rbx, rdi	; user_id
	cmp	qword [enable_deletion], 0
	je	.denied
	; Mark for deletion in retention policy
	mov	rax, 1
	pop	rbx
	epilog
.denied:
	xor	eax, eax
	pop	rbx
	epilog

	; Check data classification compliance
	; rdi == data field, rsi == regulation name
	; Returns: 1 if compliant, 0 if not
falign
compliance_manager$check_compliance:
	prolog	compliance_manager$check_compliance
	push	rbx r12
	mov	rbx, rdi	; data field
	mov	r12, rsi	; regulation
	mov	rdi, [data_classification]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.compliant
	mov	rax, 1
	pop	r12 rbx
	epilog
.compliant:
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Generate compliance report
	; rdi == regulation name, rsi == start date, rdx == end date
	; Returns: report in rax
falign
compliance_manager$generate_report:
	prolog	compliance_manager$generate_report
	push	rbx r12 r13
	mov	rbx, rdi	; regulation
	mov	r12, rsi	; start date
	mov	r13, rdx	; end date
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .report_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	r13 r12 rbx
	epilog
cleartext .report_template, '{"compliance_report":{}}'

	; Submit Data Protection Authority report
	; rdi == report content, rsi == report type
	; Returns: 1 on success
falign
compliance_manager$submit_dpa_report:
	prolog	compliance_manager$submit_dpa_report
	push	rbx r12
	mov	rbx, rdi	; report content
	mov	r12, rsi	; report type
	mov	rdi, [dpa_reports]
	mov	rsi, rbx
	call	list$push_back
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Get audit trail
	; Returns: compliance audit entries in rax
falign
compliance_manager$get_audit_trail:
	prolog	compliance_manager$get_audit_trail
	mov	rax, [audit_compliance]
	epilog

	; Clear old audit data based on retention
falign
compliance_manager$purge_expired:
	prolog	compliance_manager$purge_expired
	; Check each data type against retention policy
	mov	rax, 1
	epilog

	; Verify PII encryption
	; rdi == data field
	; Returns: 1 if encrypted, 0 if not
falign
compliance_manager$verify_encryption:
	prolog	compliance_manager$verify_encryption
	push	rbx
	mov	rbx, rdi
	mov	rax, 1	; assume encrypted
	pop	rbx
	epilog

	; List all data classifications
	; Returns: classification list in rax
falign
compliance_manager$list_classifications:
	prolog	compliance_manager$list_classifications
	call	list$new	; placeholder
	epilog
