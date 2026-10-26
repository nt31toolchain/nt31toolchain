/* __RTtypeid, __RTDynamicCast and __RTCastToVoid: the functions that the
   compiler calls for typeid of a polymorphic object and for dynamic_cast.
   nt31_eh_abi.h has the structures. */

#include "nt31_eh_abi.h"

/* The compiler passes a pointer to the subobject that holds the vftable
   pointer (for a class whose only vftable pointer is in a virtual base,
   it converts to that base first). The RTTI locator for a vftable is the
   pointer stored immediately before its first virtual function slot. */
static NT31CompleteObjectLocator *locator_from_object(void *ptr) {
    void **vftable = *(void ***)ptr;
    if (!vftable)
        return NULL;
    return ((NT31CompleteObjectLocator **)vftable)[-1];
}

/* `locator->offset` is how far the vftable pointer used to find it sits
   from the true, most-derived object's own base address -- so
   subtracting it out of wherever we found that vftable recovers that
   base, regardless of which (possibly non-primary) base subobject `ptr`
   pointed at. */
static void *complete_object_base(void *vftableHolder, NT31CompleteObjectLocator *locator) {
    if (!locator)
        return NULL;
    return (char *)vftableHolder - locator->offset;
}

NT31_CRT_WEAK void *__cdecl __RTCastToVoid(void *ptr) {
    NT31CompleteObjectLocator *locator;
    if (!ptr)
        return NULL;
    locator = locator_from_object(ptr);
    return complete_object_base(ptr, locator);
}

NT31_CRT_WEAK void *__cdecl __RTtypeid(void *ptr) {
    NT31CompleteObjectLocator *locator;
    if (!ptr)
        __nt31_throw_bad_typeid();
    locator = locator_from_object(ptr);
    if (!locator)
        __std_terminate();
    return (void *)locator->pTypeDescriptor;
}

/* Address of the base class subobject that `bcd` describes. */
static void *adjust_to_base(void *completeBase, NT31BaseClassDescriptor *bcd) {
    if (bcd->pdisp == -1) {
        /* Not reached via a virtual base: mdisp alone locates it. */
        return (char *)completeBase + bcd->mdisp;
    } else {
        /* Reached via a virtual base: completeBase+pdisp holds a
           pointer to that base's vbtable; vbtable[vdisp] (as a 32-bit
           displacement, not a pointer) gives the virtual base's offset
           from the vbtable pointer's own location; mdisp further
           adjusts within that base for a non-virtual base of it. */
        char *vbtablePtrLoc = (char *)completeBase + bcd->pdisp;
        char *vbtable = *(char **)vbtablePtrLoc;
        int32_t vbaseOffset = *(int32_t *)(vbtable + bcd->vdisp);
        return vbtablePtrLoc + vbaseOffset + bcd->mdisp;
    }
}

enum { NT31_BCD_NOT_VISIBLE = 1, NT31_BCD_AMBIGUOUS = 2 };

/* The base class array is a pre-order walk of the hierarchy: the
   `numContainedBases` entries after an entry are the bases of that entry.

   Down cast: the result is the target subobject that contains the source
   subobject, if there is exactly one. Cross cast: the result is the target
   subobject if the complete object has exactly one, and it and the source
   subobject are public. */
static void *find_target(void *completeBase, NT31ClassHierarchyDescriptor *chd, void *source,
                         NT31TypeDescriptor *sourceType, NT31TypeDescriptor *targetType) {
    void *containing = NULL, *only = NULL;
    int containingCount = 0, targetCount = 0, hidden = 0;
    int32_t i, j;

    for (i = 0; i < chd->numBaseClasses; ++i) {
        NT31BaseClassDescriptor *bcd = chd->pBaseClassArray[i];
        void *target;
        if (!nt31_type_names_match(bcd->pTypeDescriptor, targetType))
            continue;
        target = adjust_to_base(completeBase, bcd);
        if (targetCount == 0 || target != only) {
            ++targetCount;
            only = target;
        }
        if (bcd->attributes & (NT31_BCD_NOT_VISIBLE | NT31_BCD_AMBIGUOUS))
            hidden = 1;
        for (j = i + 1; j <= i + bcd->numContainedBases && j < chd->numBaseClasses; ++j) {
            NT31BaseClassDescriptor *inner = chd->pBaseClassArray[j];
            if (adjust_to_base(completeBase, inner) != source ||
                !nt31_type_names_match(inner->pTypeDescriptor, sourceType))
                continue;
            /* Access is relative to the target class: see its own array. */
            if (bcd->pClassDescriptor->pBaseClassArray[j - i]->attributes & NT31_BCD_NOT_VISIBLE)
                continue;
            if (containingCount == 0 || target != containing) {
                ++containingCount;
                containing = target;
            }
            break;
        }
        if (target == source && nt31_type_names_match(targetType, sourceType) && containingCount == 0) {
            containingCount = 1;
            containing = target;
        }
    }
    if (containingCount == 1)
        return containing;
    if (targetCount != 1 || hidden)
        return NULL;
    for (i = 0; i < chd->numBaseClasses; ++i) {
        NT31BaseClassDescriptor *bcd = chd->pBaseClassArray[i];
        if (!(bcd->attributes & NT31_BCD_NOT_VISIBLE) && adjust_to_base(completeBase, bcd) == source &&
            nt31_type_names_match(bcd->pTypeDescriptor, sourceType))
            return only;
    }
    return NULL;
}

/* `ptr` is the subobject with the vftable pointer; `vfDelta` is its offset
   from the pointer that the program cast. */
NT31_CRT_WEAK void *__cdecl __RTDynamicCast(void *ptr, long vfDelta, void *srcType, void *targetType, int isReference) {
    NT31CompleteObjectLocator *locator;

    if (!ptr)
        return NULL;

    locator = locator_from_object(ptr);
    if (locator) {
        void *result = find_target(complete_object_base(ptr, locator), locator->pClassDescriptor,
                                   (char *)ptr - vfDelta, (NT31TypeDescriptor *)srcType,
                                   (NT31TypeDescriptor *)targetType);
        if (result)
            return result;
    }

    if (isReference)
        __nt31_throw_bad_cast();
    return NULL;
}
