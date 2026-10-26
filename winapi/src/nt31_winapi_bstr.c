/* The string type of Automation (BSTR) and the VARIANT functions for a
   system without oleaut32.dll (Windows NT 3.1); see api/ole.txt. A system
   that has the DLL uses its functions for all of these, so the strings of a
   process have one owner.

   A BSTR points behind a 32-bit count of bytes; two zero bytes follow the
   text. */
#include <windows.h>
#include <ole2.h>
#include <string.h>

BSTR nt31_bstr_alloc_bytes(const char *data, UINT bytes) {
    DWORD *block = (DWORD *)HeapAlloc(GetProcessHeap(), 0, sizeof(DWORD) + bytes + sizeof(OLECHAR));
    char *text;
    if (block == NULL)
        return NULL;
    *block = bytes;
    text = (char *)(block + 1);
    if (data != NULL)
        memcpy(text, data, bytes);
    else
        memset(text, 0, bytes);
    text[bytes] = 0;
    text[bytes + 1] = 0;
    return (BSTR)text;
}

BSTR nt31_bstr_alloc(const OLECHAR *text) {
    return text != NULL ? nt31_bstr_alloc_bytes((const char *)text, (UINT)lstrlenW(text) * sizeof(OLECHAR)) : NULL;
}

UINT nt31_bstr_bytes(BSTR text) { return text != NULL ? ((DWORD *)text)[-1] : 0; }

void nt31_bstr_free(BSTR text) {
    if (text != NULL)
        HeapFree(GetProcessHeap(), 0, (DWORD *)text - 1);
}

int nt31_bstr_reallocate(BSTR *text, const OLECHAR *from, UINT length) {
    BSTR replacement = nt31_bstr_alloc_bytes((const char *)from, length * sizeof(OLECHAR));
    if (replacement == NULL)
        return FALSE;
    nt31_bstr_free(*text);
    *text = replacement;
    return TRUE;
}

/* Only the value types without an object: an interface pointer or an array
   needs oleaut32.dll. */
HRESULT nt31_variant_clear(VARIANTARG *variant) {
    switch (variant->vt) {
    case VT_BSTR:
        nt31_bstr_free(variant->bstrVal);
        break;
    case VT_UNKNOWN:
    case VT_DISPATCH:
        if (variant->punkVal != NULL)
            variant->punkVal->lpVtbl->Release(variant->punkVal);
        break;
    default:
        if (variant->vt & (VT_ARRAY | VT_VECTOR))
            return DISP_E_BADVARTYPE;
        break;
    }
    memset(variant, 0, sizeof(*variant));
    return S_OK;
}

HRESULT nt31_variant_copy(VARIANTARG *to, const VARIANTARG *from) {
    HRESULT result;
    if (to == from)
        return S_OK;
    if (from->vt & (VT_ARRAY | VT_VECTOR))
        return DISP_E_BADVARTYPE;
    result = nt31_variant_clear(to);
    if (FAILED(result))
        return result;
    *to = *from;
    if (from->vt == VT_BSTR && from->bstrVal != NULL) {
        to->bstrVal = nt31_bstr_alloc_bytes((const char *)from->bstrVal, nt31_bstr_bytes(from->bstrVal));
        if (to->bstrVal == NULL) {
            to->vt = VT_EMPTY;
            return E_OUTOFMEMORY;
        }
    } else if ((from->vt == VT_UNKNOWN || from->vt == VT_DISPATCH) && from->punkVal != NULL) {
        from->punkVal->lpVtbl->AddRef(from->punkVal);
    }
    return S_OK;
}

/* VariantChangeType without conversions: a value that has the type
   already is copied. */
HRESULT nt31_variant_change_type(VARIANTARG *to, VARIANTARG *from, USHORT flags, VARTYPE type) {
    (void)flags;
    if (from->vt != type)
        return DISP_E_TYPEMISMATCH;
    return nt31_variant_copy(to, from);
}
