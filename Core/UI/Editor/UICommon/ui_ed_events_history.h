// =================================================================================
// Filename:      ui_ed_events_history.h
// Description:   a container/history for editor events;
//                stores commands which were executed,
//                and also stores a reverse commands for UNDO
// 
// Created:       08.02.25  by DimaSkup
// =================================================================================
#pragma once

#include <types.h>
#include "ui_ed_cmd_base.h"
#include <string>
#include <deque>


namespace Editor
{

#if 0
struct HistoryCmdPair
{
	// a pair of commands: undo (ctrl+Z)
	// and alternative undo (alt+Z) to move forward in history
};
#endif

///////////////////////////////////////////////////////////

struct HistoryItem
{
	HistoryItem() : cmd_(), enttId_(INVALID_ENTT_ID) {}

	HistoryItem(
		const CmdBase cmd, 
		const std::string& msg, 
		const EntityID id) 
		:
		cmd_(cmd),
		msg_(msg),
		enttId_(id) {}

    CmdBase cmd_;
	std::string msg_;
    EntityID enttId_;
};

///////////////////////////////////////////////////////////

struct EventsHistory
{
	// int historyLimit = 64;
	int cmdHistoryIdx_ = 0;     // idx of out current position in history
	std::deque<HistoryItem> history_;


	// temporal history: when we hold down a mouse button we don't want to save
	//                   any micro-changes so we store these changes into the temp
	//                   history and then sum up all these changes to create
	//                   a true history event
	std::deque<HistoryItem> tempHistory_;


	void Push(const CmdBase cmd, const std::string& msg, const EntityID id);

	void CreateHistoryItem();
    void FlushTempHistory();
	HistoryItem Undo();

	bool HasHistory()     const { return !history_.empty(); }
	bool HasTempHistory() const { return !tempHistory_.empty(); }
};


extern EventsHistory g_EventsHistory;

} // namespace
