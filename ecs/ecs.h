#ifndef ECS_H_
#define ECS_H_

#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include "../sparseset.h"
#include "../darray.h"
#include "../type_aliases.h"

typedef void (*System)(void*);
typedef void (*System2)(void*, void*);
typedef struct ECSContext {
    Entity            next_entity_id;
    TypeID            next_type_id;
    u64               capacity;
    u64              *type_strides;
    DARRAY(SparseSet) sets;
} ECSContext;

#define ECS_EXTERN_COMPONENT(T)  extern TypeID ecs_id_##T
#define ECS_DECLARE_COMPONENT(T) TypeID ecs_id_##T = UINT64_MAX
#define ECS_GET_TYPE_ID(T)       ecs_id_##T

/** @brief Registers a new component in the active ECS context.
 * @param[in] T The name of the component type.
 * @warning T @b must be a complete and valid type.
 */
#define ECS_REGISTER_COMPONENT(T) \
    (ecs_id_##T = ecs_register_component(#T, sizeof(T)))

#define ECS_FOR_EACH(_ecs_T, _ecs_sys) do {\
    ECSContext *_ecs_ctx = ecs_get_context();\
    TypeID _ecs_T_ID = ECS_GET_TYPE_ID(_ecs_T);\
    if (_ecs_ctx && _ecs_T_ID < _ecs_ctx->next_type_id) {\
        assert(sizeof(_ecs_T) == _ecs_ctx->type_strides[_ecs_T_ID]);\
        u32 _ecs_size       = _ecs_ctx->sets[_ecs_T_ID].size;\
        _ecs_T *_ecs_data   = (_ecs_T *)ecs_get_data(_ecs_T_ID);\
        if (_ecs_data) {\
            for (Entity _ecs_e = 0; _ecs_e < _ecs_size; _ecs_e++) {\
                _ecs_sys(&_ecs_data[_ecs_e]);\
            }\
        }\
    }\
} while(0)

#define ECS_FOR_EACH2(_ecs_T1, _ecs_T2, _ecs_sys) do {    \
    ECSContext *_ecs_ctx = ecs_get_context();  \
    TypeID _ecs_T1_ID = ECS_GET_TYPE_ID(_ecs_T1);\
    TypeID _ecs_T2_ID = ECS_GET_TYPE_ID(_ecs_T2);\
    if (_ecs_ctx && _ecs_T1_ID < _ecs_ctx->next_type_id && _ecs_T2_ID < _ecs_ctx->next_type_id) {                            \
        u32 _ecs_size1 = _ecs_ctx->sets[_ecs_T1_ID].size;\
        u32 _ecs_size2 = _ecs_ctx->sets[_ecs_T2_ID].size;\
        if (_ecs_size1 < _ecs_size2) {\
            _ecs_T1 *_ecs_data1 = (_ecs_T1 *)ecs_get_data(_ecs_T1_ID);\
            if (_ecs_data1) {\
                Entity *_ecs_owners = ecs_get_owners(_ecs_T1_ID);\
                SparseSet *_ecs_set2 = ecs_get_set(_ecs_T2_ID);\
                for (Entity _ecs_e = 0; _ecs_e < _ecs_size1; _ecs_e++) {\
                    Entity _ecs_owner = _ecs_owners[_ecs_e];\
                    _ecs_T2* _ecs_data2 = sparse_set_get(_ecs_set2, _ecs_owner);\
                    if (_ecs_data2) {\
                        _ecs_sys(&_ecs_data1[_ecs_e], _ecs_data2);\
                    }\
                }\
            }\
        } else {\
            _ecs_T2 *_ecs_data2 = (_ecs_T2 *)ecs_get_data(_ecs_T2_ID);\
            if (_ecs_data2) {\
                Entity *_ecs_owners = ecs_get_owners(_ecs_T2_ID);\
                SparseSet* _ecs_set1 = ecs_get_set(_ecs_T1_ID);\
                for (Entity _ecs_e = 0; _ecs_e < _ecs_size2; _ecs_e++) {\
                    Entity _ecs_owner = _ecs_owners[_ecs_e];\
                    _ecs_T1* _ecs_data1 = sparse_set_get(_ecs_set1, _ecs_owner);\
                    if (_ecs_data1) {\
                        _ecs_sys(_ecs_data1, &_ecs_data2[_ecs_e]);\
                    }\
                }\
            }\
        }\
    }\
} while(0)

#define ECS_BIND_COMPONENT_TO_ENTITY(_ecs_T, _ecs_ent, ...)\
    ecs_entity_bind_component(ECS_GET_TYPE_ID(_ecs_T), _ecs_ent, ##__VA_ARGS__)

#define ECS_GET_COMPONENT(_ecs_T, _ecs_ent)\
    ((_ecs_T *) ecs_get_component(ECS_GET_TYPE_ID(_ecs_T), _ecs_ent))

/** @brief Initialises the ECS context. */
void ecs_init(void);

/** @brief Shuts down the ECS context. */
void ecs_shutdown(void);

/** @brief Generates a new @p Entity ID. */
Entity entity_create(void);


/** @brief Resets the entity ID generator back to 0. */
void entity_reset_ids(void);

/** @brief Binds a component to an entity
 * @param[in] t The @p TypeID of the component.
 * @param[in] e The @p Entity to which the component should be bound to.
 * @param[in] data A raw pointer containing the data to be bound to the @p 
 * Entity.
 * @retval true If the binding was successful.
 * @retval false If the binding failed.
 */
bool ecs_entity_bind_component(TypeID t, Entity e, void *data);

/** @brief Returns a pointer to the currently active ECS context. */
ECSContext *ecs_get_context(void);

SparseSet *ecs_get_set(TypeID t);

/** @brief Returns the component data for a given component type and entity.
 * @param[in] t The @p TypeID of the component to be retrieved.
 * @param[in] e The @p Entity to which the component belongs.
 * @return A raw pointer to the component data.
 * @retval NULL if the component could not be found.
 */
void *ecs_get_component(TypeID t, Entity e);

/** @brief Retrieves a raw pointer to the array of component data of a given 
 * type.
 * @param[in] t The component type to which the data belongs to.
 * @return A raw pointer to the array of component data of the informed type.
 * @retval NULL if @t is an invalid @p TypeID.
 */
void *ecs_get_data(TypeID t);

/** @brief Retrieves a raw pointer to the array of owners of each component of 
 * a given type.
 * @param[in] t The component type to which the data belongs to.
 * @return A raw pointer to the array of component owners of the informed type.
 * @retval NULL if @t is an invalid @p TypeID.
 */
void *ecs_get_owners(TypeID t);

/** @brief Registers a component type into the ECS.
 * @param stride The size of the component in bytes.
 * @return An unsigned 64-bit ID that identifies that component type.
 * 
 * @warning It can currently only register a single component type.
 */
TypeID ecs_register_component(const char *name, u64 stride);



/** @brief Applies a system to a component type.
 * @details For each entity that owns a component of type @p t, this 
 * function applies the user-defined callback function @p sys. The callback 
 * function @b must have a `void function(void*)` signature.
 * 
 * @param[in] t The @p TypeID of the component to operate on.
 * @param[in] sys A pointer to the callback function that operates on the 
 * components of type @p t.
 */
void ecs_for_each(TypeID t, System sys);

/** @brief Applies a system to two component types.
 * @details For each entity that owns components of types @p t1 and @p t2, this 
 * function applies the user-defined callback function @p sys. The callback 
 * function @b must have a `void function(void*, void*)` signature.
 * 
 * It is guaranteed that the first argument provided to the @p sys callback 
 * will be of type @p t1, and the second argument provided will be of type 
 * @p t2.
 * 
 * @param[in] t1 The @p TypeID of the first component.
 * @param[in] t2 The @p TypeID of the second component.
 * @param[in] sys A pointer to the callback function that operates on the two 
 * components @p t1 and @p t2.
 */
void ecs_for_each2(TypeID t1, TypeID t2, System2 sys);

/** @brief Debugging function that prints all values held by the ECS context. 
 */
void ecs_debug_show(void);

#endif