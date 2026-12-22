# Direction-Based Scheduling

The proposed scheduler uses the shared `requests[100]` pool and two independent elevator states.

1. A request becomes eligible when its request time is reached.
2. The scheduler checks each elevator's direction, route suitability and reserved capacity.
3. Reserved capacity includes passengers already onboard and groups already assigned for pickup.
4. A group is assigned only if the elevator can carry it without exceeding six passengers. If one elevator cannot fit the group, the other suitable elevator is checked. If neither can accept it, the request remains pending.
5. An elevator may serve multiple suitable requests on its current route, subject to capacity.
6. The elevator serves pickup and destination stops ahead in its current direction.
7. When no assigned stop remains ahead, it reverses if an assigned stop remains behind; otherwise it becomes idle.
8. The simulation continues until all valid requests are completed or the safety limit is reached.

A request must contain 1-6 passengers. A request of 7 or more passengers is rejected in full; it is not divided into smaller trips.

Example same-direction route: Floor 1 -> Floor 3 -> Floor 7. If a passenger group is dropped off at Floor 3 and another assigned group is waiting there in the same route direction, the elevator can pick them up before continuing to Floor 7.

Request Time is a simulation-clock value in seconds. Each floor movement advances the simulation clock by one second.
