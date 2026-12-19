#ifndef LOT_VIEW_H
#define LOT_VIEW_H

#include "controllers/GateController.h"
#include "controllers/LotController.h"

namespace lot_view {
void showAvailabilityScreen(LotController& lotController);
void gateCheckScreen(GateController& gateController);
void correctCountScreen(LotController& lotController);
void runLotMenu(LotController& lotController,
                GateController& gateController,
                bool isAdmin = true);
}  // namespace lot_view

#endif