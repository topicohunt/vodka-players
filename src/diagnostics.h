#ifndef VP_TRACE
#define VP_TRACE
/* Never collect screen content, account names, input text or machine IDs.
   The log is local, rotates at each new launch and can be opened in the picker. */
int vp_log_path(wchar_t *out,DWORD capacity);
void vp_begin_log(void);
void vp_note(const char *event);
#endif
