// Modèle TinyML généré automatiquement pour ESP32 (ThermoGuard AIoT)
// Entrées : [T_MEAS-0, T_celCC-0, P_ac-0, T_out-0]

#ifndef MODEL_H
#define MODEL_H

#pragma once
#include <cstdarg>
namespace Eloquent {
    namespace ML {
        namespace Port {
            class RandomForest {
                public:
                    /**
                    * Predict class for features vector
                    */
                    int predict(float *x) {
                        uint8_t votes[2] = { 0 };
                        // tree #1
                        if (x[1] <= 0.48496805131435394) {
                            if (x[0] <= 1.1999932527542114) {
                                votes[0] += 1;
                            }

                            else {
                                votes[1] += 1;
                            }
                        }

                        else {
                            if (x[0] <= 1.1999932527542114) {
                                if (x[0] <= -0.028948181308805943) {
                                    if (x[1] <= 1.1702110767364502) {
                                        votes[0] += 1;
                                    }

                                    else {
                                        if (x[2] <= 0.02807638607919216) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }
                                }

                                else {
                                    if (x[0] <= 0.44214603304862976) {
                                        if (x[2] <= 0.02807638607919216) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }

                                    else {
                                        if (x[1] <= 1.1702110767364502) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }
                                }
                            }

                            else {
                                votes[1] += 1;
                            }
                        }

                        // tree #2
                        if (x[2] <= 0.7941647171974182) {
                            if (x[2] <= -1.3508825898170471) {
                                if (x[0] <= 1.2069572806358337) {
                                    if (x[2] <= -1.6573179364204407) {
                                        if (x[0] <= -0.0903952531516552) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }

                                    else {
                                        if (x[0] <= 0.667451947927475) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }
                                }

                                else {
                                    votes[1] += 1;
                                }
                            }

                            else {
                                if (x[1] <= 1.1702110767364502) {
                                    if (x[0] <= 1.2069572806358337) {
                                        votes[0] += 1;
                                    }

                                    else {
                                        votes[1] += 1;
                                    }
                                }

                                else {
                                    if (x[2] <= 0.02807638607919216) {
                                        votes[1] += 1;
                                    }

                                    else {
                                        if (x[1] <= 1.4443082809448242) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }
                                }
                            }
                        }

                        else {
                            if (x[0] <= 1.2204756140708923) {
                                votes[0] += 1;
                            }

                            else {
                                votes[1] += 1;
                            }
                        }

                        // tree #3
                        if (x[0] <= 1.1999932527542114) {
                            if (x[1] <= 1.1702110767364502) {
                                votes[0] += 1;
                            }

                            else {
                                if (x[3] <= -0.8100743293762207) {
                                    if (x[2] <= 0.02807638607919216) {
                                        votes[1] += 1;
                                    }

                                    else {
                                        votes[0] += 1;
                                    }
                                }

                                else {
                                    if (x[2] <= 0.02807638607919216) {
                                        votes[1] += 1;
                                    }

                                    else {
                                        votes[0] += 1;
                                    }
                                }
                            }
                        }

                        else {
                            votes[1] += 1;
                        }

                        // tree #4
                        if (x[1] <= 0.48496805131435394) {
                            if (x[0] <= 1.2069572806358337) {
                                votes[0] += 1;
                            }

                            else {
                                votes[1] += 1;
                            }
                        }

                        else {
                            if (x[1] <= 1.1702110767364502) {
                                if (x[2] <= 0.48772937059402466) {
                                    if (x[0] <= 1.2204756140708923) {
                                        votes[0] += 1;
                                    }

                                    else {
                                        votes[1] += 1;
                                    }
                                }

                                else {
                                    if (x[0] <= 1.2204756140708923) {
                                        votes[0] += 1;
                                    }

                                    else {
                                        votes[1] += 1;
                                    }
                                }
                            }

                            else {
                                if (x[2] <= 0.02807638607919216) {
                                    votes[1] += 1;
                                }

                                else {
                                    if (x[0] <= 1.2204756140708923) {
                                        votes[0] += 1;
                                    }

                                    else {
                                        votes[1] += 1;
                                    }
                                }
                            }
                        }

                        // tree #5
                        if (x[1] <= 1.1702110767364502) {
                            if (x[1] <= 0.41644376516342163) {
                                if (x[1] <= 0.21087084710597992) {
                                    if (x[2] <= -1.1976649165153503) {
                                        if (x[0] <= 1.2069572806358337) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }

                                    else {
                                        if (x[0] <= 1.1999932527542114) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }
                                }

                                else {
                                    if (x[3] <= 0.5837772488594055) {
                                        if (x[0] <= 1.2204756140708923) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }

                                    else {
                                        if (x[2] <= 0.3345117121934891) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }
                                }
                            }

                            else {
                                if (x[2] <= 0.48772937059402466) {
                                    if (x[2] <= -1.3508825898170471) {
                                        if (x[0] <= 1.2204756140708923) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }

                                    else {
                                        if (x[2] <= 0.1812940537929535) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }
                                }

                                else {
                                    if (x[3] <= -0.870676577091217) {
                                        if (x[0] <= 1.2204756140708923) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }

                                    else {
                                        if (x[2] <= 0.755860298871994) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }
                                }
                            }
                        }

                        else {
                            if (x[2] <= 0.02807638607919216) {
                                votes[1] += 1;
                            }

                            else {
                                if (x[3] <= -0.0979979857802391) {
                                    if (x[1] <= 1.3072596788406372) {
                                        if (x[0] <= 1.1692696809768677) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }

                                    else {
                                        if (x[0] <= 1.2204756140708923) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }
                                }

                                else {
                                    if (x[0] <= 1.2204756140708923) {
                                        votes[0] += 1;
                                    }

                                    else {
                                        votes[1] += 1;
                                    }
                                }
                            }
                        }

                        // tree #6
                        if (x[2] <= 0.755860298871994) {
                            if (x[0] <= 1.1999932527542114) {
                                if (x[1] <= 1.1702110767364502) {
                                    votes[0] += 1;
                                }

                                else {
                                    if (x[0] <= -0.2542541101574898) {
                                        if (x[1] <= 1.4443082809448242) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }

                                    else {
                                        if (x[3] <= 0.8261862397193909) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }
                                }
                            }

                            else {
                                votes[1] += 1;
                            }
                        }

                        else {
                            if (x[1] <= 0.41644376516342163) {
                                if (x[0] <= 1.2069572806358337) {
                                    votes[0] += 1;
                                }

                                else {
                                    votes[1] += 1;
                                }
                            }

                            else {
                                if (x[0] <= 1.2204756140708923) {
                                    votes[0] += 1;
                                }

                                else {
                                    votes[1] += 1;
                                }
                            }
                        }

                        // tree #7
                        if (x[0] <= 1.1999932527542114) {
                            if (x[2] <= 0.02807638607919216) {
                                if (x[1] <= 1.1702110767364502) {
                                    votes[0] += 1;
                                }

                                else {
                                    votes[1] += 1;
                                }
                            }

                            else {
                                votes[0] += 1;
                            }
                        }

                        else {
                            votes[1] += 1;
                        }

                        // tree #8
                        if (x[0] <= 1.1999932527542114) {
                            if (x[1] <= 1.1702110767364502) {
                                votes[0] += 1;
                            }

                            else {
                                if (x[0] <= -0.2542541101574898) {
                                    if (x[2] <= 0.02807638607919216) {
                                        votes[1] += 1;
                                    }

                                    else {
                                        votes[0] += 1;
                                    }
                                }

                                else {
                                    if (x[2] <= 0.02807638607919216) {
                                        votes[1] += 1;
                                    }

                                    else {
                                        votes[0] += 1;
                                    }
                                }
                            }
                        }

                        else {
                            votes[1] += 1;
                        }

                        // tree #9
                        if (x[0] <= 1.1999932527542114) {
                            if (x[1] <= 1.1702110767364502) {
                                votes[0] += 1;
                            }

                            else {
                                if (x[3] <= -0.7040204107761383) {
                                    if (x[2] <= 0.02807638607919216) {
                                        votes[1] += 1;
                                    }

                                    else {
                                        votes[0] += 1;
                                    }
                                }

                                else {
                                    if (x[1] <= 1.5128325819969177) {
                                        if (x[2] <= 0.02807638607919216) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }

                                    else {
                                        if (x[0] <= 0.44214603304862976) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }
                                }
                            }
                        }

                        else {
                            votes[1] += 1;
                        }

                        // tree #10
                        if (x[1] <= 0.41644376516342163) {
                            if (x[1] <= 0.27939514070749283) {
                                if (x[0] <= 1.1999932527542114) {
                                    votes[0] += 1;
                                }

                                else {
                                    votes[1] += 1;
                                }
                            }

                            else {
                                if (x[0] <= 1.2204756140708923) {
                                    votes[0] += 1;
                                }

                                else {
                                    votes[1] += 1;
                                }
                            }
                        }

                        else {
                            if (x[1] <= 1.1702110767364502) {
                                if (x[2] <= 0.3345117121934891) {
                                    if (x[2] <= -1.3508825898170471) {
                                        if (x[0] <= 1.2204756140708923) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }

                                    else {
                                        if (x[3] <= -0.7797732055187225) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }
                                }

                                else {
                                    if (x[0] <= 1.2204756140708923) {
                                        votes[0] += 1;
                                    }

                                    else {
                                        votes[1] += 1;
                                    }
                                }
                            }

                            else {
                                if (x[3] <= -0.7040204107761383) {
                                    if (x[0] <= 0.2987695336341858) {
                                        if (x[2] <= 0.02807638607919216) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }

                                    else {
                                        if (x[0] <= 1.1999932527542114) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }
                                }

                                else {
                                    if (x[2] <= 0.02807638607919216) {
                                        votes[1] += 1;
                                    }

                                    else {
                                        if (x[2] <= 0.7941647171974182) {
                                            votes[0] += 1;
                                        }

                                        else {
                                            votes[1] += 1;
                                        }
                                    }
                                }
                            }
                        }

                        // tree #11
                        if (x[0] <= 1.1999932527542114) {
                            if (x[2] <= 0.02807638607919216) {
                                if (x[1] <= 1.1702110767364502) {
                                    votes[0] += 1;
                                }

                                else {
                                    votes[1] += 1;
                                }
                            }

                            else {
                                votes[0] += 1;
                            }
                        }

                        else {
                            votes[1] += 1;
                        }

                        // tree #12
                        if (x[1] <= 0.48496805131435394) {
                            if (x[0] <= 1.2069572806358337) {
                                votes[0] += 1;
                            }

                            else {
                                votes[1] += 1;
                            }
                        }

                        else {
                            if (x[0] <= 1.1999932527542114) {
                                if (x[0] <= 0.38069896399974823) {
                                    if (x[1] <= 1.1702110767364502) {
                                        votes[0] += 1;
                                    }

                                    else {
                                        if (x[2] <= 0.02807638607919216) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }
                                }

                                else {
                                    if (x[1] <= 1.1702110767364502) {
                                        votes[0] += 1;
                                    }

                                    else {
                                        if (x[2] <= 0.02807638607919216) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }
                                }
                            }

                            else {
                                votes[1] += 1;
                            }
                        }

                        // tree #13
                        if (x[0] <= 1.1999932527542114) {
                            if (x[1] <= 1.1702110767364502) {
                                votes[0] += 1;
                            }

                            else {
                                if (x[2] <= 0.02807638607919216) {
                                    votes[1] += 1;
                                }

                                else {
                                    votes[0] += 1;
                                }
                            }
                        }

                        else {
                            votes[1] += 1;
                        }

                        // tree #14
                        if (x[0] <= 1.1999932527542114) {
                            if (x[1] <= 1.1702110767364502) {
                                votes[0] += 1;
                            }

                            else {
                                if (x[2] <= 0.02807638607919216) {
                                    votes[1] += 1;
                                }

                                else {
                                    votes[0] += 1;
                                }
                            }
                        }

                        else {
                            votes[1] += 1;
                        }

                        // tree #15
                        if (x[3] <= 1.6291660070419312) {
                            if (x[0] <= 1.1999932527542114) {
                                if (x[1] <= 1.1702110767364502) {
                                    votes[0] += 1;
                                }

                                else {
                                    if (x[0] <= -0.2542541101574898) {
                                        if (x[2] <= 0.02807638607919216) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }

                                    else {
                                        if (x[2] <= 0.02807638607919216) {
                                            votes[1] += 1;
                                        }

                                        else {
                                            votes[0] += 1;
                                        }
                                    }
                                }
                            }

                            else {
                                votes[1] += 1;
                            }
                        }

                        else {
                            if (x[0] <= 1.2204756140708923) {
                                if (x[1] <= 1.2387353777885437) {
                                    votes[0] += 1;
                                }

                                else {
                                    if (x[2] <= 0.02807638607919216) {
                                        votes[1] += 1;
                                    }

                                    else {
                                        votes[0] += 1;
                                    }
                                }
                            }

                            else {
                                votes[1] += 1;
                            }
                        }

                        // return argmax of votes
                        uint8_t classIdx = 0;
                        float maxVotes = votes[0];

                        for (uint8_t i = 1; i < 2; i++) {
                            if (votes[i] > maxVotes) {
                                classIdx = i;
                                maxVotes = votes[i];
                            }
                        }

                        return classIdx;
                    }

                    /**
                    * Predict readable class name
                    */
                    const char* predictLabel(float *x) {
                        return idxToLabel(predict(x));
                    }

                    /**
                    * Convert class idx to readable name
                    */
                    const char* idxToLabel(uint8_t classIdx) {
                        switch (classIdx) {
                            case 0:
                            return "NORMAL";
                            case 1:
                            return "ANOMALIE_THERMIQUE";
                            default:
                            return "Houston we have a problem";
                        }
                    }

                protected:
                };
            }
        }
    }
#endif // MODEL_H
