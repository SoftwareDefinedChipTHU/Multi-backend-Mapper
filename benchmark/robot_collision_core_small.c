#define EDGE_COUNT 3
#define SAMPLE_COUNT 3
#define OBSTACLE_COUNT 2
#define BOUND 8

int robot_collision_core_small(const int *start_x,
                               const int *start_y,
                               const int *goal_x,
                               const int *goal_y,
                               const int *obstacle_x0,
                               const int *obstacle_y0,
                               const int *obstacle_x1,
                               const int *obstacle_y1,
                               int *collision_out)
{
    int invalid_count = 0;
    int edge;

    for (edge = 0; edge < EDGE_COUNT; ++edge) {
        int sx = start_x[edge];
        int sy = start_y[edge];
        int dx = goal_x[edge] - sx;
        int dy = goal_y[edge] - sy;
        int collision = 0;
        int sample;

        for (sample = 0; sample < SAMPLE_COUNT; ++sample) {
            int x = sx + dx * sample / (SAMPLE_COUNT - 1);
            int y = sy + dy * sample / (SAMPLE_COUNT - 1);
            int obstacle;

            if (x < -BOUND || x > BOUND || y < -BOUND || y > BOUND) {
                collision = 1;
                break;
            }

            for (obstacle = 0; obstacle < OBSTACLE_COUNT; ++obstacle) {
                if (x >= obstacle_x0[obstacle] &&
                    x <= obstacle_x1[obstacle] &&
                    y >= obstacle_y0[obstacle] &&
                    y <= obstacle_y1[obstacle]) {
                    collision = 1;
                    break;
                }
            }

            if (collision != 0) {
                break;
            }
        }

        collision_out[edge] = collision;
        invalid_count += collision;
    }

    return invalid_count == 0;
}
