#ifndef UAM_STATES_HPP
#define UAM_STATES_HPP
#include <uORB/topics/uam_states.h>

class MavlinkStreamUamStates : public MavlinkStream
{
public:
	static MavlinkStream *new_instance(Mavlink *mavlink) { return new MavlinkStreamUamStates(mavlink); }
	static constexpr const char *get_name_static() { return "UAM_STATES"; }
	static constexpr uint16_t get_id_static() { return MAVLINK_MSG_ID_UAM_STATES; }

	const char *get_name() const override { return get_name_static(); }
	uint16_t get_id() override { return get_id_static(); }

	unsigned get_size() override
	{
		return _sub.advertised() ? MAVLINK_MSG_ID_UAM_STATES_LEN + MAVLINK_NUM_NON_PAYLOAD_BYTES : 0;
	}

private:
	explicit MavlinkStreamUamStates(Mavlink *mavlink) : MavlinkStream(mavlink) {}

	uORB::Subscription _sub{ORB_ID(uam_states)};

	bool send() override
	{
		uam_states_s s;

		if (_sub.update(&s)) {
			mavlink_uam_states_t msg{};
			msg.time_usec   = s.timestamp;
			msg.posx = s.posx; msg.posy = s.posy; msg.posz = s.posz;
			msg.roll = s.roll; msg.pitch = s.pitch; msg.yaw = s.yaw;
			msg.linkone = s.linkone;
			msg.linktwo = s.linktwo;
			mavlink_msg_uam_states_send_struct(_mavlink->get_channel(), &msg);
			return true;
		}
		return false;
	}
};
#endif