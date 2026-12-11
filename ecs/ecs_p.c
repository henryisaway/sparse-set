#include <stdio.h>
#include "ecs.h"

typedef struct {
    u32 x;
    u32 y;
} Position;

typedef struct {
    u32 x;
    u32 y;
} Velocity;

typedef u32 Health;

ECS_DECLARE_COMPONENT(Position);
ECS_DECLARE_COMPONENT(Velocity);
ECS_DECLARE_COMPONENT(Health);

int main(void) {
    ecs_init();

    entity_reset_ids();

    ECS_REGISTER_COMPONENT(Position);
    ECS_REGISTER_COMPONENT(Velocity);
    ECS_REGISTER_COMPONENT(Health);

    Entity player = entity_create();

    ECS_BIND_COMPONENT_TO_ENTITY(Position, player, &(Position){.x = 5, .y = 2});
    ECS_BIND_COMPONENT_TO_ENTITY(Velocity, player, &(Velocity){.x = 1, .y = 2});
    ECS_BIND_COMPONENT_TO_ENTITY(Health, player, &(u32){100});

    Position *pos = ECS_GET_COMPONENT(Position, player);
    printf("The position of Entity %lu is {%u, %u}\n", player, pos->x, pos->y);

    Velocity *vel = ECS_GET_COMPONENT(Velocity, player);
    printf("The velocity of Entity %lu is {%u, %u}\n", player, vel->x, vel->y);

    Health *hp = ECS_GET_COMPONENT(Health, player);
    printf("The health of Entity %lu is %u\n", player, *hp);

    ecs_debug_show();

    ecs_shutdown();
    return 0;
}